/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics object system to represent Fast64 player model actors with real time physics

========================================================================
*/

#include "customMath.h"
#include "physics_object.h"


/***********************************************************************

	Physics Object System

***********************************************************************/

/**
 * @brief Rebuild the phys obj's phys chains using its captured attachment axes and selected reset angle.
 *
 * This function is to be called after the pinned limbs have been positioned for the current frame. If the 
 * attachment axes are unavailable, the caller can retry on a later draw.
 *
 * @param physObj   Physics object whose phys chains should be rebuilt
 * @param scale     Current scale used to place the object's phys limbs
 * 
 * @return 1 if all chains were reset successfully, or 0 otherwise
 */
u8 PhysObject_TryResetShape(PhysObject* physObj, f32 scale) {
    // If attachment directional axes associated with phys obj are unavailable, don't run this function.
    if (!physObj->attachment.axesReady) {
        return 0;
    }

    // Return the phys chains of the input physics object.
    return PhysChain_ResetChains(physObj->physLimbs, physObj->bodyPartsPos, physObj->def->chains, 
        physObj->def->chainCount, &physObj->attachment.axes, physObj->rotLimits.resetAngle, scale);
}


/**
 * @brief Connect the physics object's limb and bone pointer tables to the actor's storage.
 *
 * For each physics index, store the address of the corresponding limb or bone in the object's pointer table. 
 * Call after assigning def, physLimbs, and physBones on the physics object and before calling 
 * PhysObject_Init.
 *
 * @param physObj  Physics object with writable phys limb and phys bone pointer tables. Each table must have
 *                 room for the corresponding count in PhysObjectDef.
 * @param limbs    Actor-owned array containing at least def->limbCount physics limbs
 * @param bones    Actor-owned array containing at least def->boneCount physics bones
 */
void PhysObject_BindLimbsAndBones(PhysObject* physObj, PhysLimb limbs[], PhysBone bones[]) {
    const PhysObjectDef* def = physObj->def;

    // Connect each physics index to the limb or bone stored on the specified phys object.
    for (int i = 0; i < def->limbCount; i++) {
        physObj->physLimbs[i] = &limbs[i];
    }

    for (int i = 0; i < def->boneCount; i++) {
        physObj->physBones[i] = &bones[i];
    }
}


/**
 * @brief Initialize the physics object's skeleton root, phys limbs, and phys bones.
 *
 * Call after assigning the object's model definition and arrays, setting the actor's scale, and 
 * initializing the skeleton and the player's physics state.
 *
 * @param physObj           Physics object with its definition and arrays assigned
 * @param physActor         Actor that owns the physics skeleton
 * @param playerActor       Player actor whose starting rotations the object inherits
 * @param jointTable        Joint table of the physics object's skeleton
 * @param initialWorldPos   Starting world position chosen for the attachment
 * @param pinnedVelocity    Initial velocity assigned to the pinned phys limbs
 */
void PhysObject_Init(PhysObject* physObj, Actor* physActor, const Actor* playerActor, Vec3s jointTable[], 
    Vec3f initialWorldPos, Vec3f pinnedVelocity) {
    const PhysObjectDef* def = physObj->def;

    // Place the physics actor at its attachment and initialize the skeleton root.
    PhysSkel_InitRootPose(physActor, playerActor, initialWorldPos, jointTable, def->rootPosIndex,
        def->rootRotIndex);

    // Copy each limb's default offset before calculating chain positions and bone lengths.
    // PhysChain_InitChains initializes the shared root from initialWorldPos separately.
    for (int i = 0; i < def->limbCount; i++) {
        if (i == def->rootLimb) {
            continue;
        }

        physObj->physLimbs[i]->default_jointPos = def->defaultJointPos[i];
    }

    // Combine the model's settings with the actor's current scale and starting movement.
    PhysChainInitSettings settings = {
        .rootLimb = def->rootLimb,
        .worldRotation = physActor->shape.rot,
        .pinnedVelocity = pinnedVelocity,
        .scale = physActor->scale.x,
        .baseMass = def->baseMass,
        .collisionRadius = def->collisionRadius,
    };

    // Properly initialize all the phys chains attached to the physics object.
    PhysChain_InitChains(physObj->physLimbs, physObj->physBones, physObj->bodyPartsPos, initialWorldPos, 
        def->chains, def->chainCount, &settings);
}


/**
 * @brief Solve one physics frame after the actor has positioned its pinned limbs.
 *
 * Call after positioning the pinned limbs and preparing the active capsule pairs.  If there is no previous 
 * physics frame, rebuild the chains before running the solve.
 *
 * @param physObj		Physics object with its definition and arrays assigned
 * @param physActor     Actor that supplies the current scale and yaw
 * @param force         Net force calculated for this frame
 * @param velocity      Player's measured world velocity
 * @param capsulePairs  Active pairs of sphere colliders for this frame
 * @param capsuleCount  Number of active pairs in capsulePairs
 *
 * @return Whether the frame was skipped, solved, or rebuilt and solved.
 */
PhysObjectFrameResult PhysObject_SolveFrame(PhysObject* physObj, const Actor* physActor, Vec3f force, 
    Vec3f velocity, PhysSphereCollider* capsulePairs[][2], int capsuleCount) {
	const PhysObjectDef* physDef = physObj->def;
	
	// By default, set the result state of the physics object frame result to solved
	PhysObjectFrameResult result = PHYS_OBJECT_FRAME_SOLVED;

	// If there is no valid previous frame physics values, then reset the unpinned phys limbs into
    // valid pre-set cloth shape before starting the substep simulation
    // If there is no valid previous frame physics values, then reset the unpinned phys limbs into
    // valid pre-set cloth shape before starting the substep simulation
	if (!physObj->simHistory.ready) {
		if (!PhysObject_TryResetShape(physObj, physActor->scale.x)) {
			return PHYS_OBJECT_FRAME_SKIPPED;
		}

		// Use the rebuilt positions as the starting positions for this frame's substeps.
		for (int i = 0; i < physDef->limbCount; i++) {
			physObj->prevPins[i] = physObj->physLimbs[i]->curr_pos;
		}

		result = PHYS_OBJECT_FRAME_RESET_AND_SOLVED;
	}

    // If hard reset is pending, prepare phys chains to ignore sideways distance limit and colliders.
    int frameCapsuleCount = capsuleCount;
    int frameConnectionCount = physObj->connectionCount;

    if (result == PHYS_OBJECT_FRAME_RESET_AND_SOLVED && physObj->pendingHardReset) {
        frameCapsuleCount = 0;              // Have phys chains ignore colliders
        frameConnectionCount = 0;           // Have phys chains ignore sideways limit to each other
        physObj->pendingHardReset = 0;      // Disable hard reset pending status
    }

    PhysSimFrame frame = {
        // Phys limbs, bones, chains, and the currently selected rotation limits
        .physlimbs = physObj->physLimbs,
        .physbones = physObj->physBones,
        .physchains = physDef->chains,
        .rotLimits = &physObj->rotLimits.limits,
        .limbCount = physDef->limbCount,
        .boneCount = physDef->boneCount,
        .chainCount = physDef->chainCount,
        .rootIndex = physDef->rootLimb,

        // Simulation settings supplied by the model
        .substeps = physDef->substeps,
        .iterBudget = physDef->iterBudget,
        .exitSearchSteps = physDef->exitSearchSteps,
        .maxYaw = CustomMath_DegreeToBinaryAngle(physDef->maxYawDegrees),

        // Movement and attachment directions for the current frame
        .force = force,
        .velocity = velocity,
        .axes = physObj->attachment.axes,
        .axesReady = physObj->attachment.axesReady,
        .scale = physActor->scale.x,
        .yaw = physActor->shape.rot.y,

        // Working arrays sized for this physics object
        .prevPins = physObj->prevPins,
        .targetPins = physObj->targetPins,
        .targetLengths = physObj->targetLengths,
        .outwardDirs = physObj->outwardDirs,
        .outwardReady = physObj->outwardReady,

        // Active sphere pairs and space for their calculated capsule geometry
        .capsulePairs = capsulePairs,
        .preparedCapsules = physObj->preparedCapsules,
        .capsuleCount = frameCapsuleCount,

        // Move the live sphere colliders toward their current frame targets at each substep.
        .interpolated = physObj->interpolated,
        .prevSpheres = physObj->prevSpheres,
        .targetSpheres = physObj->targetSpheres,
        .interpolatedCount = physObj->interpolatedCount,

        // Use the same neighboring limb pairs for sideways limits and midpoint collisions.
        .connections = physObj->connections,
        .connectionCount = frameConnectionCount,
    };

    PhysSim_SolveFrame(&frame, &physObj->simHistory);
	return result;
}


/**
 * @brief Update the physics object's limb positions using the captured player limb pose.
 *
 * If a reset was requested, reinitialize the player's measured movement and collapse the physics limbs 
 * to the attachment position. The model's solveOnResetFrame setting determines whether to continue 
 * solving on this draw or wait until the next one.
 *
 * For a draw that proceeds, convert the captured player limb rotation into the rotation used by the 
 * physics object's skeleton root. Position the root and pinned limbs, prepare the active colliders, and 
 * solve the physics chains for the frame.
 *
 * @param physObj           Physics object with its attachment pose captured for this draw
 * @param physActor         Actor that owns the physics object's skeleton
 * @param player            Player whose limb the physics object is attached to
 * @param physPlayer        Measured player movement used by this object's Verlet simulation
 * @param jointTable        Joint table of the physics object's skeleton
 * @param rootXOffset       Binary-angle offset added to the captured limb's Z rotation to get skeleton 
 *                          root's X rotation
 * @param negateRootZ       Set to 1 to negate the captured limb's X rotation when assigning it to the 
 *                          skeleton root's Z rotation, or 0 to use it directly
 * @param force             Net force calculated for this physics update
 * @param activePairs       Working array for active capsule endpoint pairs, with room for every potential 
 *                          pair configured on this physics object
 *
 * @return  PHYS_OBJECT_FRAME_SKIPPED if the solve was deferred or the shape could not be rebuilt, 
 *          PHYS_OBJECT_FRAME_SOLVED if the existing shape was used, or
 *          PHYS_OBJECT_FRAME_RESET_AND_SOLVED if the shape was rebuilt before solving.
 */
PhysObjectFrameResult PhysObject_UpdateBodyPartsPos(PhysObject* physObj, Actor* physActor, Player* player, 
    PhysPlayer* physPlayer, Vec3s jointTable[], s32 rootXOffset, u8 negateRootZ, Vec3f force,
    PhysSphereCollider* activePairs[][2]) {
    // Save the player's previous position as the physics actor's previous position.
    Math_Vec3f_Copy(&physActor->prevPos, &player->actor.prevPos);

    /********************************
     Reset phys limbs after map change
    ********************************/
    // Rebase the limbs at the attachment after a map change or another reset request.
    if (physObj->needsReset) {
        // Check if reset setting is set to Hard Reset (2), where phys chains would be reset while ignoring the
        // preset sideways limit and colliders for the phys chains in the phys object.
        if (physObj->needsReset == PHYS_RESET_HARD) {
            physObj->pendingHardReset = 1;
        }

        Verlet_InitPhysPlayer(physPlayer, player);
        physObj->needsReset = 0;
        physObj->simHistory.ready = 0;

        // Reset rest of phys object's limbs to current torso position
        Verlet_CollapseLimbsToPosition(physObj->physLimbs, physObj->def->limbCount, physObj->attachment.worldPos);

        if (!physObj->def->solveOnResetFrame) {
            return PHYS_OBJECT_FRAME_SKIPPED;
        }
    }

    /********************************
     Calibrate overcoat's rotation to torso limb's rotation
    ********************************/
    // Convert the captured limb rotation into the model's skeleton root rotation.
    // The physics actor inherits the player's shape yaw, so remove it from root Y.
    Vec3s limbRot = physObj->attachment.worldRot;
    Vec3s rootJointRot;

    rootJointRot.x = (s16)(limbRot.z + rootXOffset);
    rootJointRot.y = (s16)(limbRot.y - player->actor.shape.rot.y - 16384);

    if (negateRootZ) {
        rootJointRot.z = (s16)(-limbRot.x);
    } else {
        rootJointRot.z = limbRot.x;
    }

    // Save the previous pin positions, then place the root and pins for this draw.
    PhysObject_PreparePinnedPose(physObj, physActor, &player->actor, jointTable, rootJointRot);

    /********************************
     Prepare colliders
    ********************************/
    // Scale the sphere radii and collect the capsule pairs active for this draw.
    s16 capsuleCount = PhysObject_PrepareColliders(physObj, player->actor.scale.x / 0.01f, activePairs);

    /********************************
     Physics Operations
    ********************************/
	// First, reset the overcoat's phys limbs' positions after a physics reset if the reset happened.
	// Then, run the physics operations (e.g. position changes, constraints, etc.) across multiple
    // substeps using current movement and active collider pairs.
    return PhysObject_SolveFrame(physObj, physActor, force, physPlayer->curr_vel, activePairs, capsuleCount);
}


/**
 * @brief Position the physics object's root and pinned limb of chains for the current frame's draw.
 *
 * Save the previous limb positions before moving the root or pinned limbs. The solver uses the 
 * previous and current pinned positions to move the anchors across its substeps.
 *
 * @param physObj       Physics object with its attachment pose captured for this draw
 * @param physActor     Actor that owns the physics skeleton
 * @param playerActor   Player actor providing the current scale and shape rotation
 * @param jointTable    Joint table of physics object's skeleton
 * @param rootJointRot  Rotation calculated for this model's skeleton root
 */
void PhysObject_PreparePinnedPose(PhysObject* physObj, Actor* physActor, const Actor* playerActor, 
    Vec3s jointTable[], Vec3s rootJointRot) {
    const PhysObjectDef* physDef = physObj->def;

    // Save starting positions before moving the root and pinned limbs of chains
    for (int i = 0; i < physDef->limbCount; i++) {
        physObj->prevPins[i] = physObj->physLimbs[i]->curr_pos;
    }

    // Place the physics actor at the captured player limb.
    physActor->scale = playerActor->scale;
    physActor->world.pos = physObj->attachment.worldPos;
    physActor->shape.rot = playerActor->shape.rot;

    // Place the shared phys root at the attachment. The actor already gives the world position, so 
    // the skeleton root's position offset is zero.
    physObj->bodyPartsPos[physDef->rootLimb] = physObj->attachment.worldPos;
    physObj->physLimbs[physDef->rootLimb]->curr_pos = physObj->attachment.worldPos;
    jointTable[physDef->rootPosIndex] = (Vec3s){ 0, 0, 0 };
    jointTable[physDef->rootRotIndex] = rootJointRot;

    // Position each chain's pinned anchor using the model's root rotation.
    PhysChain_UpdatePinnedLimbs(physObj->physLimbs, physObj->bodyPartsPos, physDef->chains, 
        physDef->chainCount, physObj->attachment.worldPos, rootJointRot, playerActor->shape.rot, 
        physActor->scale.x);
}


/**
 * @brief Save the world position, rotation, and directional axes of the player limb that this physics 
 *        object attaches to.
 *
 * Call from Player_PostLimbDrawGameplay when the selected player limb is drawn.
 *
 * @param physObj   Physics object attached to the selected player limb
 * @param limbMtx   Current matrix of that player limb
 */
void PhysObject_CaptureAttachment(PhysObject* physObj, MtxF* limbMtx) {
    PhysAttachmentPose* attachment = &physObj->attachment;

    // The matrix's translation gives the player limb's world position.
    attachment->worldPos = (Vec3f){ limbMtx->xw, limbMtx->yw, limbMtx->zw };

    // Save the player's limb's world rotation for the physics actor's root rotation calculation.
    Matrix_MtxFToYXZRot(limbMtx, &attachment->worldRot, 1);

    // Save the directions used to rebuild the chains and apply their rotation limits.
    attachment->axesReady = CustomMath_CaptureLimitAxes(limbMtx, &attachment->axes.forwardDir, 
        &attachment->axes.leftDir, &attachment->axes.downDir);
}


/**
 * @brief Select the reset angle and chain rotation limits for this physics object.
 *
 * @param physObj           Physics object receiving the selected settings
 * @param player            Player passed to the model's animation checks
 * @param allowAlternatives Whether conditional and pending presets apply in the current form
 * @param pendingPreset     Preset from a pending actor event, or NULL for ordinary selection
 */
void PhysObject_UpdateRotationSettings(PhysObject* physObj, Player* player, u8 allowAlternatives, 
    const PhysChainRotationPreset* pendingPreset) {
    const PhysObjectDef* physDef = physObj->def;
    const PhysChainRotationPreset* preset = physDef->defaultRotation;

    if (allowAlternatives) {
        preset = PhysChain_SelectRotationPreset(player, preset, physDef->rotationEntries, 
            physDef->rotationEntryCount);

        if (pendingPreset != NULL) {
            preset = pendingPreset;
        }
    }

    PhysChain_UpdateRotationSettings(&physObj->rotLimits, preset);
}


/**
 * @brief Update sphere colliders attached to the player limb being drawn and capture the attachment 
 *        pose when this is the physics object's selected player limb.
 *
 * Call from Player_PostLimbDrawGameplay while the current matrix belongs to limbIndex.
 *
 * @param physObj   Physics object whose colliders and attachment pose are being updated
 * @param limbIndex Index of the player skeleton limb currently being drawn
 */
void PhysObject_OnPlayerLimbDraw(PhysObject* physObj, s32 limbIndex) {
    // Move any sphere colliders attached to this player limb to their world positions.
    PhysCol_UpdateSphereCentersForLimb(physObj->colliderEntries, physObj->colliderEntryCount,
        limbIndex);

    // Capture the position, rotation, and axes of the selected attachment limb.
    if (limbIndex == physObj->def->playerAttachmentLimb) {
        PhysObject_CaptureAttachment(physObj, Matrix_GetCurrent());
    }
}


/**
 * @brief Update an attached physics object's phys limb positions and skeleton joint rotations.
 *
 * Call once per eligible, unpaused draw (frame) after the player's limb draw hooks have captured the 
 * attachment pose and collider positions. Measure the player's movement, calculate the net force, and 
 * update the physics limbs using this model's root rotation settings.
 *
 * Once the physics update produces a pose, rotate each chain's skeleton joints from its simulated bone 
 * positions. The caller can then draw the skeleton using the joint table.
 *
 * @param physObj       Physics object containing the model definition and simulation state
 * @param physActor     Actor that owns the attached skeleton
 * @param player        Player whose movement and captured limb pose drive the attachment
 * @param physPlayer    Player motion history used by this physics object
 * @param jointTable    Attached actor's skeleton joint table to update for drawing
 * @param activePairs   Working array with room for every potential capsule pair on this object
 *
 * @return PHYS_OBJECT_FRAME_SKIPPED if the solve was skipped,
 *         PHYS_OBJECT_FRAME_SOLVED if the existing chain shape was used, or
 *         PHYS_OBJECT_FRAME_RESET_AND_SOLVED if the chains were rebuilt before solving.
 */
PhysObjectFrameResult PhysObject_UpdatePose(PhysObject* physObj, Actor* physActor, Player* player, 
    PhysPlayer* physPlayer, Vec3s jointTable[], PhysSphereCollider* activePairs[][2]) {
    const PhysObjectDef* physDef = physObj->def;
    Vec3f netForce = { 0.0f, 0.0f, 0.0f };

    // Measure movement once for this attachment and calculate the force for this draw.
    Verlet_UpdatePhysPlayerVelocity(physPlayer, player);
    Verlet_CalcNetForce(physPlayer, physDef->gravity, &netForce);

    // Position the root and pinned limbs, prepare colliders, and proceed with physics on phys obj
    PhysObjectFrameResult frameResult = PhysObject_UpdateBodyPartsPos(physObj, physActor, player, 
        physPlayer, jointTable, physDef->rootXOffset, physDef->negateRootZ, netForce, activePairs);

    // A skipped reset has no solved bone positions to use for joint rotation.
    if (frameResult == PHYS_OBJECT_FRAME_SKIPPED) {
        return frameResult;
    }

    // Write the calculated phys chain rotations into the actual actor skeleton.
    PhysSkel_RotateJoints(physActor->shape.rot, jointTable, physDef->rootRotIndex, physObj->physBones, 
        physDef->chains, physDef->chainCount, physDef->firstBoneRotation);

    return frameResult;
}


/**
 * @brief Update this physics object's sphere radii and collect its active capsule pairs.
 *
 * Call after the player limb draw hook has positioned the sphere colliders.
 *
 * @param physObj        Physics object whose collider entries and potential pairs are assigned
 * @param colliderScale  Scale applied to the selected sphere radii for this frame
 * @param activePairs    Output array with room for every potential pair
 *
 * @return Number of active capsule pairs written to activePairs
 */
s16 PhysObject_PrepareColliders(PhysObject* physObj, f32 colliderScale,
    PhysSphereCollider* activePairs[][2]) {
    PhysCol_UpdateSphereRadii(physObj->colliderEntries, physObj->colliderEntryCount, colliderScale);

    return PhysCol_BuildActiveCapsulePairs(physObj->potentialPairs, physObj->potentialPairCount, 
        activePairs);
}