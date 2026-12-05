/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics chain and limb system to be used alongside verlet physics designed for Majora's Mask Recomp

========================================================================
*/

#include "physics_chain.h"
#include "customMath.h"
#include "math.h"


/*
=================
Zero Macros
=================
*/
// These macros were set up for position-calculation operations to avoid using pure zero values
// Note: NEED TO MAKE THEM MORE DESCRIPTIVE
#define PHYS_CHAIN_EPSILON  0.000001f
#define PHYS_CHAIN_EPSILON2 0.00000001f


/***********************************************************************

	Physics Chain and Limbs

***********************************************************************/

/**
 * @brief Apply the selected reset angle and rotation limits to a physics object actor setting
 *
 * The reset calculation uses degrees. The rotation limiter uses binary angles.
 * The number of upper bones with an inward restriction comes from the actor.
 * 
 * @param actorSettings     Rotation and reset settings for actor
 * @param chainRotPreset    Reset angle toward outward direction and rotation limit for chains
 * @param numTopBones       Number of upper half of bones in chain that cannot rotate inwards
 */
void PhysChain_UpdateRotationSettings(PhysChainActorRotationSettings* actorSettings, 
    const PhysChainRotationPreset* chainRotPreset) {
    // Set reset angle to physics object actor setting
    actorSettings->resetAngle = chainRotPreset->resetAngle;
    // Set upper chain limit angle to physics object actor setting
    actorSettings->limits.currUpperChainLimAngle = CustomMath_DegreeToBinaryAngle(chainRotPreset->upperChainLimAngle);
    // Set lower chain limit angle to physics object actor setting
    actorSettings->limits.currLowerChainLimAngle = CustomMath_DegreeToBinaryAngle(chainRotPreset->lowerChainLimAngle);
}


/**
 * @brief Select the first rotation preset whose actor-provided check succeeds. Use the default preset when no 
 *        entry matches.
 * 
 * @param player            Player actor
 * @param defaultPreset     Default rotation preset for phys chain
 * @param rotPresetEntries  Array of Phys chain rotation preset entries
 * @param entryCount        Number of phys chain rotation preset entries in given array of entries
 * 
 * @returns First rotation preset that passes actor-provided check
 */
const PhysChainRotationPreset* PhysChain_SelectRotationPreset(Player* player,
    const PhysChainRotationPreset* defaultPreset, const PhysChainRotationPresetEntry rotPresetEntries[], 
    int entryCount) {
    for (int i = 0; i < entryCount; i++) {
        if (rotPresetEntries[i].customCheck(player)) {
            return rotPresetEntries[i].preset;
        }
    }

    return defaultPreset;
}


/**
 * @brief Calculate the world direction pointing outward from player for input phys chain.
 *
 * Each chain specifies how much of the player's current forward and left directions to use. For example, a 
 * phys chain on the player model's back uses -1 forward and 0 left.
 *
 * @param physChain     Phys chain containing the forward and left direction scales.
 * @param forwardAxis   Player's forward direction for this reset or simulation substep.
 * @param leftAxis      Player's left direction for this reset or simulation substep.
 * @param outwardDir    Destination for the calculated outward direction.
 *
 * @return 1 if the direction could be normalized, otherwise 0.
 */
u8 PhysChain_GetOutwardDirection(const PhysLimbChain* physChain, Vec3f forwardAxis, Vec3f leftAxis, Vec3f* outwardDir) {
    Vec3f leftComponent;

    Math_Vec3f_ScaleAndStore(&forwardAxis, physChain->outwardForwardScale, outwardDir);
    Math_Vec3f_ScaleAndStore(&leftAxis, physChain->outwardLeftScale, &leftComponent);
    Math_Vec3f_Sum(outwardDir, &leftComponent, outwardDir);

    f32 lengthSq = Math3D_Vec3fMagnitudeSq(outwardDir);
    if (lengthSq <= PHYS_CHAIN_EPSILON) {
        return 0;
    }

    Math_Vec3f_Scale(outwardDir, 1.f / sqrtf(lengthSq));
    return 1;
}


/**
 * @brief Initialize the phys limbs and phys bones belonging to target physics chain.
 *
 * The first phys limb in the chain is pinned and connected to the supplied root limb. Remaining phys 
 * limbs are movable and connected to the preceding chain limb.
 *
 * Note: The root phys limb and its bodyPartsPos entry must already be initialized. Each chain's phys 
 * limb's default_jointPos must also be assigned before using this function.
 *
 * @param gPhysLimbs        Array of physics limb pointers
 * @param gPhysBones        Array of physics bone pointers
 * @param bodyPartsPos      Array receiving initialized limb positions
 * @param physChain         Description of the chain being initialized
 * @param physChainSettings Initialization settings for this physics chain
 */
void PhysChain_InitChain(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[],
    const PhysLimbChain* physChain, const PhysChainInitSettings* physChainSettings) {
    Vec3f noVelocity = {0.f, 0.f, 0.f};

    // The existing rotation helper accepts a mutable rotation pointer.
    Vec3s worldRotation = physChainSettings->worldRotation;

    // Iterate through each row of phys limbs
    for (int physLimbRow = 0; physLimbRow < physChain->limbCount; physLimbRow++) {
        // Get current limb index of this chain of phys limbs.
        int currLimbIdx = physChain->startLimb + physLimbRow;

        // The chain's first phys limb attaches to the shared root phys limb.
        // Subsequent limbs attach to the preceding limb in this chain.
        int parentIdx;

        // If currently pointing to the first phys limb of the chain, the parent would be the
        // root limb.
        if (physLimbRow == 0) {
            parentIdx = physChainSettings->rootLimb;
        }
        // Else, get the parent phys limb of the current phys limb.
        else {
            parentIdx = currLimbIdx - 1;
        }

        // Translate the default joint pos of current phys limb according to the chain's world 
        // rotation.
        Vec3s rotatedOffset = {0, 0, 0};
        CustomMath_Vec3s_Rotate(&gPhysLimbs[currLimbIdx]->default_jointPos, &worldRotation,
            &rotatedOffset);

        // Scale the rotated offset to match the physics object's size.
        Vec3f transformVec = {0.f, 0.f, 0.f};
        CustomMath_Vec3s_Scale_ToVec3f(&rotatedOffset, physChainSettings->scale, &transformVec);

        // Calculate current phys limb's initial position relative to its parent.
        Math_Vec3f_Sum(&bodyPartsPos[parentIdx], &transformVec, &bodyPartsPos[currLimbIdx]);

        // Preserve the existing mass progression down the phys chain.
        f32 limbMass = physChainSettings->baseMass * (physLimbRow + 1);

        // Only the first phys limb in the phys chain is pinned and receives the supplied velocity.
        u8 pinStatus = 0;
        Vec3f initialVelocity = noVelocity;

        // If this is the first phys limb in the chain, then it should be pinned.
        // WARNING: If multiple limbs are to be pinned, then this should be expanded upon.
        if (physLimbRow == 0) {
            pinStatus = 1;
            initialVelocity = physChainSettings->pinnedVelocity;
        }

        // Initialize the phys limb in this phys chain.
        Verlet_InitLimb(gPhysLimbs[currLimbIdx], bodyPartsPos[currLimbIdx], initialVelocity, limbMass,
            pinStatus, physChainSettings->collisionRadius);

        // The first bone connects the root to the pinned chain anchor. 
        // Each subsequent bone connects neighboring chain limbs.
        Verlet_InitBone(gPhysBones[physChain->startBone + physLimbRow], gPhysLimbs[parentIdx], 
            gPhysLimbs[currLimbIdx]);
    }
}


/**
 * @brief Initialize the shared pinned root and all phys chains attached to it.
 *
 * The actor supplies the root's initial world position. Each chain's first pinned limb is initialized relative to 
 * that root by PhysChain_InitChain.
 *
 * @param gPhysLimbs        Array of physics limb pointers
 * @param gPhysBones        Array of physics bone pointers
 * @param bodyPartsPos      Array receiving the rebuilt limb positions
 * @param rootWorldPos      Root limb's current world position
 * @param physChains        Array of phys chains attached to target root
 * @param chainCount        Nubmer of chains tied to shared pinned root
 * @param physChainSettings Initialization settings for this physics chain
 */
void PhysChain_InitChains(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[], Vec3f rootWorldPos, 
    const PhysLimbChain physChains[], int chainCount, const PhysChainInitSettings* physChainSettings) {
    // Get root limb of phys chains
    int rootLimbIdx = physChainSettings->rootLimb;
    PhysLimb* rootLimb = gPhysLimbs[rootLimbIdx];

    // PhysChain_InitChain reads this position when placing each chain's pinned limb.
    bodyPartsPos[rootLimbIdx] = rootWorldPos;

    Verlet_InitLimb(rootLimb, rootWorldPos, physChainSettings->pinnedVelocity, physChainSettings->baseMass, 1, 
        physChainSettings->collisionRadius);

    // Preserve the root default position stored by the actor's original setup.
    Math_Vec3f_ToVec3s(&rootLimb->default_jointPos, &rootWorldPos);

    // Initialize every phys chain tied to root limb
    for (int chain = 0; chain < chainCount; chain++) {
        PhysChain_InitChain(gPhysLimbs, gPhysBones, bodyPartsPos, &physChains[chain], physChainSettings);
    }
}


/**
 * @brief Reset one chain's positions and clear its movement history.
 *
 * Preserve the first pinned limb's current position. Position each subsequent
 * limb along the reset direction using its scaled default offset length.
 *
 * Clear movement history for every limb in the chain, including its pinned anchor.
 *
 * @param gPhysLimbs            Array of physics limb pointers
 * @param bodyPartsPos          Array receiving the rebuilt limb positions
 * @param physChain             Description of the chain being reset
 * @param physDirectionFrame    Forward, left, and down directions for this physics object
 * @param resetAngle            Reset angle (in degrees) where positive points upward
 * @param scale                 Physics object scale, where its absolute value is used
 *
 * @return 1 if the chain was reset, otherwise 0
 */
u8 PhysChain_ResetChain(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], const PhysLimbChain* physChain,
    const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, f32 scale) {
    // Copy the direction axes into local vectors.
    Vec3f downDirection = physDirectionFrame->downDir;

    // Validate and normalize the downward direction.
    f32 downLengthSq = Math3D_Vec3fMagnitudeSq(&downDirection);
    // Validate by checking if downward direction vector length is greater than 0
    if (downLengthSq <= PHYS_CHAIN_EPSILON) {
        return 0;
    }

    /********************************
     Calculate downward and outward directions of current reset angle
    ********************************/
    // Normalize downward direction vector.
    Math_Vec3f_Scale(&downDirection, 1.f / sqrtf(downLengthSq));

    // Get this chain's outward direction from its forward and left direction scales.
    Vec3f outwardDirection;
    if (!PhysChain_GetOutwardDirection(physChain, physDirectionFrame->forwardDir,
            physDirectionFrame->leftDir, &outwardDirection)) {
        return 0;
    }

    s16 resetBinaryAngle = CustomMath_DegreeToBinaryAngle(resetAngle);
    f32 resetOutwardDirScale = Math_CosS(resetBinaryAngle);
    f32 resetUpwardDirScale = Math_SinS(resetBinaryAngle);

    /********************************
     Calculate reset direction of chain in world space
    ********************************/
    // Combine outward and upward directions to obtain the reset direction.
    Vec3f outwardOffset = {0.f, 0.f, 0.f};
    Vec3f downOffset = {0.f, 0.f, 0.f};
    Vec3f resetDir = {0.f, 0.f, 0.f};
    Math_Vec3f_ScaleAndStore(&outwardDirection, resetOutwardDirScale, &outwardOffset);
    Math_Vec3f_ScaleAndStore(&downDirection, resetUpwardDirScale, &downOffset);
    Math_Vec3f_Diff(&outwardOffset, &downOffset, &resetDir);

    // Validate the final reset direction before modifying any limbs.
    f32 resetDirLengthSq = Math3D_Vec3fMagnitudeSq(&resetDir);
    // Validate by checking if reset direction vector length is greater than 0
    if (resetDirLengthSq <= PHYS_CHAIN_EPSILON) {
        return 0;
    }
    // Normalize reset direction vector.
    Math_Vec3f_Scale(&resetDir, 1.f / sqrtf(resetDirLengthSq));

    f32 actorScale = fabsf(scale);

    /********************************
     Reset all the phys limbs' position in world space based on reset direction
    ********************************/
    // Go through each phys limb in the current chain and reset each limb's world position based on
    // the calculated reset direction. Start from the first unpinned phys limb; row 0 is the pinned anchor, 
    // so its position is preserved.
    for (int currLimbInChain = 1; currLimbInChain < physChain->limbCount; currLimbInChain++) {
        // Get the current phys limb's actual index in the entire gPhysLimbs set.
        int currLimbIdx = physChain->startLimb + currLimbInChain;

        // Get the parent phys limb and current phys limb from gPhysLimbs.
        PhysLimb* parentPhysLimb = gPhysLimbs[currLimbIdx - 1];
        PhysLimb* currPhysLimb = gPhysLimbs[currLimbIdx];

        // Get the default offset of current phys limb from parent phys limb.
        Vec3f defaultJointOffset = { currPhysLimb->default_jointPos.x, currPhysLimb->default_jointPos.y, 
            currPhysLimb->default_jointPos.z};

        // Calculate the length of the default offset and scale it based on bone length (scaled to actor)
        f32 physBoneLength = sqrtf(Math3D_Vec3fMagnitudeSq(&defaultJointOffset));
        f32 worldBoneLength = physBoneLength * actorScale;

        // Calculate offset from parent phys limb to current phys limb.
        Vec3f parentToCurrLimbOffset = {0.f, 0.f, 0.f};
        // Scale the reset direction to the phys bone length.
        Math_Vec3f_ScaleAndStore(&resetDir, worldBoneLength, &parentToCurrLimbOffset);

        // Apply that offset to the parent phys limb's position in world space.
        Math_Vec3f_Sum(&parentPhysLimb->curr_pos, &parentToCurrLimbOffset, &currPhysLimb->curr_pos);

        // Store the newly calculated position in bodyPartsPos.
        Math_Vec3f_Copy(&bodyPartsPos[currLimbIdx], &currPhysLimb->curr_pos);
    }

    /********************************
     Reset velocity and prev position of all phys limbs of physics object's chain
    ********************************/
    // Clear movement history for this chain, including its pinned anchor.
    Vec3f noVelocity = {0.f, 0.f, 0.f};

    // Clear history only for this chain, including its pinned anchor.
    for (int currLimbInChain = 0; currLimbInChain < physChain->limbCount; currLimbInChain++) {
        PhysLimb* currPhysLimb = gPhysLimbs[physChain->startLimb + currLimbInChain];

        Math_Vec3f_Copy(&currPhysLimb->prev_pos, &currPhysLimb->curr_pos);  // Reset previous position
        Math_Vec3f_Copy(&currPhysLimb->curr_vel, &noVelocity);              // Reset current velocity
        Math_Vec3f_Copy(&currPhysLimb->prev_vel, &noVelocity);              // Reset previous velocity
    }

    return 1;
}


/**
 * @brief Reset each phys chain using the given direction axes and reset angle.
 *
 * @param gPhysLimbs            Array of physics limb pointers
 * @param bodyPartPos           Output entry in the actor's bodyPartsPos array
 * @param physChains            Array of phys chains attached to target root
 * @param chainCount            Nubmer of chains tied to shared pinned root
 * @param physDirectionFrame    Forward, left, and down directions for this physics object
 * @param resetAngle            Reset angle (in degrees) where positive points upward
 * @param scale             Scale applied to the rotated default offset
 * 
 * @return 1 if every chain reset successfully, otherwise 0.
 */
u8 PhysChain_ResetChains(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], const PhysLimbChain physChains[], 
    int chainCount, const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, f32 scale) {
    // Iterate through every phys chain and reset each of them
    for (int chain = 0; chain < chainCount; chain++) {
        // Reset current chain. Return 0 if at least one of them fails to reset.
        if (!PhysChain_ResetChain(gPhysLimbs, bodyPartsPos, &physChains[chain], physDirectionFrame, 
            resetAngle, scale)) {
            return 0;
        }
    }

    return 1;
}


/**
 * @brief Update a pinned phys limb's position using its root attachment.
 *
 * Rotate the phys limb's default offset by the root joint rotation, then by the world rotation. Scale 
 * that offset and add it to the root's world position.
 *
 * Preserve the previous position and velocity before updating the limb.
 *
 * @param physLimb          Pinned phys limb to update
 * @param rootWorldPos      Root limb's current world position
 * @param rootJointRotation Root joint rotation expressed as binary angles
 * @param worldRotation     World rotation expressed as binary angles
 * @param scale             Scale applied to the rotated default offset
 * @param bodyPartPos       Output entry in the actor's bodyPartsPos array
 */
void PhysChain_UpdatePinnedLimb(PhysLimb* physLimb, Vec3f rootWorldPos, Vec3s rootJointRotation,
    Vec3s worldRotation, f32 scale, Vec3f* bodyPartPos) {
    // Save pinned phys limb's previous position and velocity
    Math_Vec3f_Copy(&physLimb->prev_pos, &physLimb->curr_pos);
    Math_Vec3f_Copy(&physLimb->prev_vel, &physLimb->curr_vel);

    // Rotate the default offset by the root joint's rotation.
    Vec3s rootRotatedOffset = {0, 0, 0};
    CustomMath_Vec3s_Rotate(&physLimb->default_jointPos, &rootJointRotation, &rootRotatedOffset);

    // Rotate the resulting offset by the supplied world rotation.
    Vec3s worldRotatedOffset = {0, 0, 0};
    CustomMath_Vec3s_Rotate(&rootRotatedOffset, &worldRotation, &worldRotatedOffset);

    // Scale the rotated offset to match the physics object's size.
    Vec3f transformVec = {0.f, 0.f, 0.f};
    CustomMath_Vec3s_Scale_ToVec3f(&worldRotatedOffset, scale, &transformVec);

    // Calculate the attachment position relative to the root limb.
    Math_Vec3f_Sum(&rootWorldPos, &transformVec, bodyPartPos);

    // Update the pinned limb's current position.
    Math_Vec3f_Copy(&physLimb->curr_pos, bodyPartPos);

    // Calculate velocity from the change in position.
    Math_Vec3f_Diff(&physLimb->curr_pos, &physLimb->prev_pos, &physLimb->curr_vel);
}


/**
 * @brief Update the pinned starting limb of each phys chain from the object's root.
 *
 * Each chain's startLimb identifies its pinned limb and the matching entry in bodyPartsPos. 
 * All chains use the root position and rotations supplied by the actor.
 *
 * @param gPhysLimbs        Physics object's array of phys limb pointers
 * @param bodyPartsPos      World positions of the physics object's body parts
 * @param physChains        Phys chains whose pinned starting limbs will be updated
 * @param chainCount        Number of entries in physChains
 * @param rootWorldPos      Current world position of the physics object's root
 * @param rootJointRotation Current rotation of the physics object's root joint
 * @param playerRotation    Player actor's shape rotation
 * @param scale             Physics object actor's current scale
 */
void PhysChain_UpdatePinnedLimbs(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[],
    const PhysLimbChain physChains[], int chainCount, Vec3f rootWorldPos, Vec3s rootJointRotation, 
    Vec3s playerRotation, f32 scale) {
    // Go through each phys chain to update each pinned limb
    for (int chain = 0; chain < chainCount; chain++) {
        // Get the starting limb index of the current phys chain
        s16 pinnedLimbIdx = physChains[chain].startLimb;

        // Update that pinned limb
        PhysChain_UpdatePinnedLimb(gPhysLimbs[pinnedLimbIdx], rootWorldPos, rootJointRotation, 
            playerRotation, scale, &bodyPartsPos[pinnedLimbIdx]);
    }
}


/**
 * @brief Limit a phys bone's inward and upward direction.
 * 
 * This function limits the upward direction and inward direction (if indicated in 'limitInward'
 * argument), of a given phys bone, indicated by its input 'parentPhysLimb' and 'childPhysLimb'. This
 * function is used so that the phys bones do not exceed its horizontal limit to prevent unwanted 
 * flapping behavior.
 * 
 * Regarding inward direction of the phys bone, whether the inward direction limit should be applied or
 * not is indicated with the 'limitInward' argument. When this is '1', then the 'outwardDir' is used 
 * as reference to push the phys bone that is going inward too much.
 *
 * This function is a manual fix/adjustment of the physics system that sometimes rotate or bend bones in 
 * extreme or unwanted directions during some animations that have severe movement of the player's limbs.
 * 
 * Keep the following prerequisites in mind when using this function:
 * 
 *  1. Supply normalized, perpendicular outward and down directions.
 * 
 *  2. The child limb must be movable.
 * 
 *  3. Limit angles must remain strictly between -90 and +90 degrees, expressed as binary angles.
 *
 * @param parentPhysLimb    Parent endpoint of the phys bone
 * @param childPhysLimb     Movable child endpoint of the phys bone
 * @param outwardDir        Direction considered outward for this chain
 * @param downAxis          Physics object's downward direction
 * @param limitInward       Boolean on whether inward rotation should be restricted
 * @param maxUpwardRotLim   Upward rotation limit expressed as a binary angle
 */
void PhysChain_ApplyBoneRotationLimit(PhysLimb* parentPhysLimb, PhysLimb* childPhysLimb, Vec3f outwardDir,
    Vec3f downAxis, u8 limitInward, s16 maxUpwardRotLim) {
    // Calculate the direction vector from parent phys limb to child phys limb.
    Vec3f directionVec = {0.f, 0.f, 0.f};
    Math_Vec3f_Diff(&childPhysLimb->curr_pos, &parentPhysLimb->curr_pos, &directionVec);

    // Check if the direction vector is valid by checking if it does not have a length of zero.
    f32 originalLengthSq = Math3D_Vec3fMagnitudeSq(&directionVec);
    if (originalLengthSq < PHYS_CHAIN_EPSILON2) {
        return;
    }

    // This vector will carry the new direction of the phys limb after the limits have been applied.
    Vec3f adjustedDirVec = {0.f, 0.f, 0.f};
    Math_Vec3f_Copy(&adjustedDirVec, &directionVec);

    // Flag that indicates if the direction of the phys bone was changed
    u8 physBoneAdjusted = 0;

    /********************************
     Remove Inward Rotation of Phys Bone
    ********************************/
    // This part of the code only runs when indicated via boolean argument limitInward.
    // To limit the inward motions of the current phys bone (indicated by child phys limb and parent phys
    // limb), remove the inward rotation from the current direction of the phys bone.
    // Note: This part of the function is designed specifically for the "upper phys bones" of the current
    //       chain of phys limbs. There may be use for it for lower phys bones eventually, however, so
    //       keep that in mind while moving forward.
    if (limitInward) {
        // Calculate just how much in the specified outward direction the bone is currently going in.
        f32 outwardRotAmount = CustomMath_Vec3f_Dot(&adjustedDirVec, &outwardDir);

        // If the outward rotation amount is negative, that means it's going inward.
        // Remove the inward direction by subtracting the current direction of the phys bone by its 
        // outward direction scaled by the outward amount (which is negative, meaning that this is an 
        // inward direction).
        if (outwardRotAmount < 0.f) {
            Vec3f inwardRotAmount = {0.f, 0.f, 0.f};
            Math_Vec3f_ScaleAndStore(&outwardDir, outwardRotAmount, &inwardRotAmount);
            Math_Vec3f_Diff(&directionVec, &inwardRotAmount, &adjustedDirVec);
            physBoneAdjusted = 1;
        }
    }

    /********************************
     Limit Upward Rotation
    ********************************/
    // This part of the code runs all the time.

    // This part of the code essentially prevents the current phys bone from rotating beyond the set
    // upward rotation limit of the physics object's chains of phys limbs. This upward rotation limit is 
    // provided as an argument in the function 'maxUpwardRotLim'

    // Calculate the downward component of the phys bone's direction relative to physics object.
    f32 boneDownwardComponent = CustomMath_Vec3f_Dot(&adjustedDirVec, &downAxis);

    // If the downward amount of the direction is negative, then that means it's going upward. Remove 
    // the upward direction by subtracting the current direction of the phys bone by its downward 
    // direction scaled by its downward amount (which is negative, indicating that this is an upward 
    // direction).
    if (boneDownwardComponent < 0.f) {
        // Bone's vertical amount relative to physics object expressed in world space
        Vec3f boneVerticalDir = {0.f, 0.f, 0.f};

        // Bone's horizontal amount relative to physics object expressed in world space
        Vec3f boneHorizontalDir = {0.f, 0.f, 0.f};

        // Calculate the component along the physics object's down axis.
        Math_Vec3f_ScaleAndStore(&downAxis, boneDownwardComponent, &boneVerticalDir);

        // Remove the vertical component, leaving the physics object-relative horizontal direction.
        Math_Vec3f_Diff(&adjustedDirVec, &boneVerticalDir, &boneHorizontalDir);

        //  Calculate the horizontal component of the phys bone's direction relative to physics object
        f32 boneHorizontalComponent = sqrtf(Math3D_Vec3fMagnitudeSq(&boneHorizontalDir));

        f32 allowedSin = Math_SinS(maxUpwardRotLim);
        f32 allowedCos = Math_CosS(maxUpwardRotLim);

        // Calculate the permitted upward component from the limit angle.
        f32 minDownLength = (-boneHorizontalComponent) * (allowedSin / allowedCos);

        // Check if the bone is pointing upward beyond the allowed upward angle.
        if (boneDownwardComponent < minDownLength) {
            // If the horizontal component of the phys bone's orientation relative to its physics obj is 
            // greater than 0, then preserve the horizontal component of the phys bone while replacing 
            // the vertical component of the phys bone's orientation relative to the physics obj with the 
            // allowed value.
            if (boneHorizontalComponent > PHYS_CHAIN_EPSILON) {
                // Preserve the horizontal component and replace the vertical one.
                Vec3f allowedVerticalDir = {0.f, 0.f, 0.f};
                Math_Vec3f_ScaleAndStore(&downAxis, minDownLength, &allowedVerticalDir);
                Math_Vec3f_Sum(&boneHorizontalDir, &allowedVerticalDir, &adjustedDirVec);
            }
            // Else, if the horizontal component of the phys bone's orientation relative to the phys obj 
            // is NOT greater than zero, but max upward rotation limb for the chain of phys limbs is 
            // greater than 0 degrees, then take the phys bone's chain's outward horizontal direction 
            // vector, tilt it by the max upward rotation limit, and match the phys bone's orientation to
            // match the chain's tilted orientation.
            else if (maxUpwardRotLim > 0) {
                // A nearly vertical bone needs an outward direction to tilt toward.
                Vec3f allowedOutwardDir = {0.f, 0.f, 0.f};
                Vec3f allowedDownDir = {0.f, 0.f, 0.f};

                Math_Vec3f_ScaleAndStore(&outwardDir, allowedCos, &allowedOutwardDir);
                Math_Vec3f_ScaleAndStore(&downAxis, allowedSin, &allowedDownDir);
                Math_Vec3f_Diff(&allowedOutwardDir, &allowedDownDir, &adjustedDirVec);
            }
            // Else, move on with the horizontal direction of the bone.
            else {
                Math_Vec3f_Copy(&adjustedDirVec, &boneHorizontalDir);
            }

            // Indicate in flag that phys bone was adjusted.
            physBoneAdjusted = 1;
        }
    }

    // Leave the function if the phys bone's direction was not adjusted.
    if (!physBoneAdjusted) {
        return;
    }

    /********************************
     Preserve the original bone length
    ********************************/
    // If the phys bone direction was adjusted, then verify if the direction of the phys bone is valid 
    // (as in, not the length of 0). 
    f32 allowedLengthSq = Math3D_Vec3fMagnitudeSq(&adjustedDirVec);

    // If the recalculated phys bone direction has the length of zero, then set the phys bone's direction 
    // as completely downward based on its down direction axis.
    if (allowedLengthSq < PHYS_CHAIN_EPSILON) {
        Math_Vec3f_Copy(&adjustedDirVec, &downAxis);
        allowedLengthSq = Math3D_Vec3fMagnitudeSq(&adjustedDirVec);
    }

    // Rescale the phys bone's length to its original length while preserving its direction.
    Math_Vec3f_Scale(&adjustedDirVec, sqrtf(originalLengthSq / allowedLengthSq));

    // Change the phys bone's child phys limb's position based on the new direction vector from the phys 
    // bone's parent phys limb.
    Math_Vec3f_Sum(&parentPhysLimb->curr_pos, &adjustedDirVec, &childPhysLimb->curr_pos);
}


/**
 * @brief Apply inward and upward rotation limits to target physics chain.
 *
 * Process the segments from the pinned anchor end of the phys chain. The root-to-anchor bone is excluded.
 *
 * The first numTopBonesWithNoInwardRot segments receive inward restriction and the upper-chain angle limit. 
 * Remaining lower half of the chain's phys limbs use the lower-chain angle limit.
 *
 * Supply valid normalized outward and down directions. Phys limbs following the pinned phys limb must be 
 * movable.
 *
 * @param gPhysLimbs    Array of physics limb pointers
 * @param physChain     Phys chain of phys limbs being corrected with rotation limits
 * @param outwardDir    Direction considered outward for this chain
 * @param downAxis      Physics object's downward direction
 * @param rotLimits     Current rotation-limit settings
 */
void PhysChain_ApplyChainRotationLimits(PhysLimb* gPhysLimbs[], const PhysLimbChain* physChain, 
    Vec3f outwardDir, Vec3f downAxis, const PhysChainRotationSettings* rotLimits) {
    // Point to the starting phys limb of the given physics chain
    int startLimbIdx = physChain->startLimb;

    // Get the count of the bones in the given chain
    int boneCount = physChain->limbCount - 1;

    // Go through every phys limb to get the phys bone and apply the rotation limit to the bones
    for (int currPhysLimb = 0; currPhysLimb < boneCount; currPhysLimb++) {
        // Restrict inward rotation for the specified number of top segments.
        u8 limitInward = (currPhysLimb < physChain->numTopBonesWithNoInwardRot);

        // Preserve the existing upper/lower angle selection.
        s16 maxUpAngle;
        // If current phys limb is in the top half of the phys chain, then use upper chain angle limit.
        if (limitInward) {
            maxUpAngle = rotLimits->currUpperChainLimAngle;
        }
        // Else, then use the lower chain angle limit.
        else {
            maxUpAngle = rotLimits->currLowerChainLimAngle;
        }

        // Find this segment's parent and child limbs to get the bone.
        PhysLimb* parentPhysLimb = gPhysLimbs[startLimbIdx + currPhysLimb];
        PhysLimb* childPhysLimb = gPhysLimbs[startLimbIdx + currPhysLimb + 1];

        // Apply the bone rotation limit
        PhysChain_ApplyBoneRotationLimit(parentPhysLimb, childPhysLimb, outwardDir, downAxis, limitInward, 
            maxUpAngle);
    }
}