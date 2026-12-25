/*
========================================================================

Player Verlet Physics API Header File

by BigMetalHead12

2026

DESC:
    Header file for providing Player Verlet Physics API's functions to project

========================================================================
*/

#ifndef __PLAYER_VPHYS_API__
#define __PLAYER_VPHYS_API__

#include "modding.h"
#include "ultra64.h"
#include "global.h"
#include "math.h"

/***********************************************************************

	API Metadata Macro Settings

***********************************************************************/

#define PLAYER_VPHYS_MOD_ID "bmh_player_vphys_api"

#ifdef PLAYER_VPHYS_BUILDING_MOD
    // When compiling Player VPhys itself, these act as normal C prototypes.
    #define PLAYER_VPHYS_IMPORT(func) func;
#else
    // When compiling Jackie Mod Redux (or another mod), these become RECOMP_IMPORTs
    #define PLAYER_VPHYS_IMPORT(func) RECOMP_IMPORT(PLAYER_VPHYS_MOD_ID, func)
#endif


/***********************************************************************

	1. Verlet Integration (verlet_physics.h)

***********************************************************************/

/* 
==================
    Structs
==================
*/

// Tracks the player's world-space motion history for Verlet physics forces
typedef struct {
    Vec3f   curr_pos;       // Player's current world-space position
    Vec3f   prev_pos;       // Player's previous frame world-space position
    Vec3f   curr_vel;       // Current frame world-space velocity (curr_pos - prev_pos)
    Vec3f   prev_vel;       // Previous frame world-space velocity
    Vec3s   rot;            // Player's current world-space rotation in 16-bit binary angles
} PhysPlayer;


// Single simulated point mass/node in a Verlet physics chain.
typedef struct {
    Vec3f   curr_pos;           // Current world-space position for this frame/substep
    Vec3f   prev_pos;           // Previous world-space position used for Verlet integration
    Vec3f   alt_curr_pos;       // Alternate current position buffer
    Vec3f   alt_prev_pos;       // Alternate previous position buffer
    Vec3f   curr_vel;           // Current world-space velocity derived from position change
    Vec3f   prev_vel;           // Previous substep/frame world-space velocity
    Vec3s   default_jointPos;   // Default unscaled offset from this limb's parent in Fast64 joint space
    f32     mass;               // Mass used to scale applied forces during Verlet integration
    u8      pinned;             // Non-zero if driven directly by the player skeleton (immune to Verlet forces/collisions)
    f32     collision_radius;   // Sphere radius around @c curr_pos tested against colliders
} PhysLimb;


// Distance-constrained bone connecting two adjacent Verlet physics limbs.
typedef struct {
    PhysLimb*   limb_a;         // Parent (or first) physics limb endpoint
    PhysLimb*   limb_b;         // Child (or second) physics limb endpoint
    f32         bone_length;    // Target rest distance between limb_a and limb_b in world units
} PhysBone;


/* 
==================
    Functions
==================
*/

/**
 * @brief Initialize the player's world velocity and rotation for Verlet Integration.
 * 
 * @param target_player     Phys player object representing player that is used for Verlet Integration
 * @param player            Player actor to take world velocity and rotation from
 */
PLAYER_VPHYS_IMPORT(void Verlet_InitPhysPlayer(PhysPlayer* target_player, Player* player))


/**
 * @brief Update the player's velocity for Verlet Integration.
 * 
 * @param target_player     Phys player object representing player that is used for Verlet Integration
 * @param player            Player actor to take world velocity and rotation from
 */
PLAYER_VPHYS_IMPORT(void Verlet_UpdatePhysPlayerVelocity(PhysPlayer* target_player, Player* player))


/**
 * @brief Calculate the net force based on gravity and movement acceleration.
 * 
 * Note: Currently, this function does not do much aside from applying gravity to the net force.
 * 
 * @param target_player     Phys player object representing player that is used for Verlet Integration
 * @param grav_force        Gravity force being applied to target player
 * @param net_force         Net force on player (currently only taking gravity)
 */
PLAYER_VPHYS_IMPORT(void Verlet_CalcNetForce(PhysPlayer* target_player, f32 grav_force, Vec3f* net_force))


/**
 * @brief Initialize target phys limb with input position, velocity, mass, and pin status
 * 
 * The function also applies small colliders on the phys limbs themselves to help with collision if needed.
 * 
 * @param target_limb               Target phys limb to apply physics data to
 * @param pos                       Position of target phys limb
 * @param vel                       World velocity of target phys limb
 * @param limb_mass                 Mass of target phys limb
 * @param pin_status                Is target phys limb pinned or unpinned?
 * @param sphere_collider_radius    Small sphere collider to apply to target phys limb
 */
PLAYER_VPHYS_IMPORT(void Verlet_InitLimb(PhysLimb* target_limb, Vec3f pos, Vec3f vel, f32 limb_mass, \
    u8 pin_status, f32 sphere_collider_radius))


/**
 * @brief Move all phys limbs to the same world position and clear their movement.
 *
 * During a physics reset, the actor provides its current attachment position. Each limb starts there 
 * with matching current and previous positions and zero velocity. The actor can then rebuild its 
 * phys chains from that position.
 *
 * @param gPhysLimbs    Physics object's array of phys limb pointers, including the root
 * @param limbCount     Number of phys limbs in the array
 * @param worldPos      World position where the phys limbs should be placed
 */
PLAYER_VPHYS_IMPORT(void Verlet_CollapseLimbsToPosition(PhysLimb* gPhysLimbs[], int limbCount, \
    Vec3f worldPos))


/**
 * @brief Update target phys limb's position based on velocity and force.
 * 
 * Note: This function assumes that delta time (dt) is 1 frame in Majora's Mask.
 * 
 * @param target_limb   Target phys limb
 * @param apply_force   Force to apply to phys limb to change its world position
 * @param apply_vel     Velocity to apply to phy slimb to change its world position
 */
PLAYER_VPHYS_IMPORT(void Verlet_LimbUpdatePos(PhysLimb* target_limb, Vec3f* apply_force, \
    Vec3f* apply_vel))


/**
 * @brief Update phys limb's position in current substep (used in overcoat physics)
 * 
 * This function is essentially a substep version of Verlet_LimbUpdatePos(). Instead of assuming a change
 * in time as a full single frame, Verlet Integration is solved based on substeps within a single frame.
 * 
 * @param target_limb   Target phys limb to be moved in current substep
 * @param apply_force   Force to apply to phys limb to change its world position
 * @param apply_vel     Velocity to apply to phy slimb to change its world position
 * @param dt            Delta time (in substep)
 */
PLAYER_VPHYS_IMPORT(void Verlet_LimbUpdatePosSubstep(PhysLimb* target_limb, Vec3f* apply_force, \
    Vec3f* apply_vel, f32 dt))


/**
 * @brief Set two phys limbs into target phys bone.
 * 
 * @param target_bone   Target phys bone that is to have the two input phys limbs
 * @param physLimb_A    Parent phys limb of target phys bone
 * @param physLimb_B    Child phys limb of target phsy bone
 */
PLAYER_VPHYS_IMPORT(void Verlet_InitBone(PhysBone* target_bone, PhysLimb* limb_a, PhysLimb* limb_b))


/**
 * @brief Apply distance constraint between the two phys limbs of target phys bone
 * 
 * This function reduces the distance between a target phys bone's two phys limbs based on the set
 * distance between the two phys limbs when the target phys bone was initialized.
 * 
 * @param target_bone   Target phys bone
 */
PLAYER_VPHYS_IMPORT(void Verlet_BoneConstraint(PhysBone* target_bone))


/***********************************************************************

	2. Physics Chain and Limb System (physics_chain)

***********************************************************************/

/* 
==================
    Structs
==================
*/

// Chain of phys limbs
typedef struct {
    s16 startLimb;              // Index value for first pinned limb of chain (excluding shared root limb)
    s16 limbCount;              // Number of limbs in the chain, including that pinned limb
    s16 startBone;              // Index of the bone connecting the shared root to the pinned limb
    f32 outwardForwardScale;    // Contribution of the forward axis. Positive = forward, negative = backward.
    f32 outwardLeftScale;       // Contribution of the left axis. Positive = left, negative = right.
    u8 numTopBonesWithNoInwardRot;  // Number of top bones that cannot rotate inward
} PhysLimbChain;


// Group of directional axes for physics object 
typedef struct {
    Vec3f forwardDir;       // Forward/Backward directional axis
    Vec3f leftDir;          // Left/Right directional axis
    Vec3f downDir;          // Down/Up directional axis
} PhysDirectionFrame;


// World position, rotation, and direction axes captured from the player limb that the physics object is 
// attached to.
typedef struct {
    Vec3f worldPos;             // Position of the selected player limb in world space
    Vec3s worldRot;             // Rotation of that limb's matrix relative to world, in binary angles
    PhysDirectionFrame axes;    // Forward, left, and down directions used by the physics object
    u8 axesReady;               // 1 if the direction axes were captured successfully
} PhysAttachmentPose;


// Initial setting for chain of phys limbs
typedef struct {
    s16 rootLimb;           // The first pinned limb of all phys chains associated with same phys object 
                            // attaches to the same phys limb (root limb).
    Vec3s worldRotation;    // Current rotation of physics object relative to the world (global)
    Vec3f pinnedVelocity;   // Initial velocity assigned to phys chain's pinned phys limb
    f32 scale;              // Multiplier applied to rotated default offsets
    f32 baseMass;           // Starting value used to calculate each limb's mass, where baseMass * (row + 1)
    f32 collisionRadius;    // Collision radius assigned to every phys limb initialized in this chain
} PhysChainInitSettings;


// Rotation limits for a chain of phys limbs. The first numTopBonesWithNoInwardRot segments receive inward 
// restriction and the upper-chain upward rotation limit. Remaining segments receive the lower-chain upward 
// rotation limit.
typedef struct {
    s16 currUpperChainLimAngle;     // Outward rotation limit (in binary angle) for upper half of phys limbs
    s16 currLowerChainLimAngle;     // Outward rotation limit (in binary angle) for lower half of phys limbs
} PhysChainRotationSettings;


// Rotation and reset angles selected together for an animation or player state (all specified in degrees)
typedef struct {
    f32 resetAngle;
    f32 upperChainLimAngle;
    f32 lowerChainLimAngle;
} PhysChainRotationPreset;


// Actor supplies its own check and the preset to use when that check succeeds.
typedef struct {
    u8 (*customCheck)(Player* player);
    const PhysChainRotationPreset* preset;
} PhysChainRotationPresetEntry;


// Settings used by the actor after its preset has been selected.
typedef struct {
    f32 resetAngle;                     // In degrees (as expected by PhysChain_ResetChains)
    PhysChainRotationSettings limits;   // Binary angles (as expected by the rotation limiter)
} PhysChainActorRotationSettings;


/* 
==================
    Functions
==================
*/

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
PLAYER_VPHYS_IMPORT(void PhysChain_UpdateRotationSettings(PhysChainActorRotationSettings* actorSettings, \
    const PhysChainRotationPreset* chainRotPreset))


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
PLAYER_VPHYS_IMPORT(const PhysChainRotationPreset* PhysChain_SelectRotationPreset(Player* player, \
    const PhysChainRotationPreset* defaultPreset, const PhysChainRotationPresetEntry entries[], int entryCount))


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
PLAYER_VPHYS_IMPORT(u8 PhysChain_GetOutwardDirection(const PhysLimbChain* physChain, Vec3f forwardAxis, \
    Vec3f leftAxis, Vec3f* outwardDir))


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
PLAYER_VPHYS_IMPORT(void PhysChain_InitChain(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[], \
    const PhysLimbChain* physChain, const PhysChainInitSettings* physChainSettings))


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
PLAYER_VPHYS_IMPORT(void PhysChain_InitChains(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[], \
    Vec3f rootWorldPos, const PhysLimbChain physChains[], int chainCount, const PhysChainInitSettings* settings))


/**
 * @brief Reset one chain's positions and clear its movement history.
 *
 * Preserve the first pinned limb's current position. Position each subsequent limb along the reset direction using 
 * its scaled default offset length.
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
PLAYER_VPHYS_IMPORT(u8 PhysChain_ResetChain(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], \
    const PhysLimbChain* physChain, const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, f32 scale))


/**
 * @brief Reset each phys chain using the given direction axes and reset angle.
 *
 * @param gPhysLimbs            Array of physics limb pointers
 * @param bodyPartPos           Output entry in the actor's bodyPartsPos array
 * @param physChains            Array of phys chains attached to target root
 * @param chainCount            Nubmer of chains tied to shared pinned root
 * @param physDirectionFrame    Forward, left, and down directions for this physics object
 * @param resetAngle            Reset angle (in degrees) where positive points upward
 * @param scale                 Scale applied to the rotated default offset
 * 
 * @return 1 if every chain reset successfully, otherwise 0.
 */
PLAYER_VPHYS_IMPORT(u8 PhysChain_ResetChains(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], \
    const PhysLimbChain physChains[], int chainCount, const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, \
    f32 scale))


/**
 * @brief Update a pinned phys limb's position using its root attachment.
 *
 * Rotate the phys limb's default offset by the root joint rotation, then by the world rotation. Scale that offset and 
 * add it to the root's world position.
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
PLAYER_VPHYS_IMPORT(void PhysChain_UpdatePinnedLimb(PhysLimb* physLimb, Vec3f rootWorldPos, Vec3s rootJointRotation, \
    Vec3s worldRotation, f32 scale, Vec3f* bodyPartPos))


/**
 * @brief Update the pinned starting limb of each phys chain from the object's root.
 *
 * Each chain's startLimb identifies its pinned limb and the matching entry in bodyPartsPos. All chains use the root 
 * position and rotations supplied by the actor.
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
PLAYER_VPHYS_IMPORT(void PhysChain_UpdatePinnedLimbs(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], \
    const PhysLimbChain physChains[], int chainCount, Vec3f rootWorldPos, Vec3s rootJointRotation, \
    Vec3s playerRotation, f32 scale))


/**
 * @brief Limit a phys bone's inward and upward direction.
 * 
 * This function limits the upward direction and inward direction (if indicated in 'limitInward' argument), of a given
 * phys bone, indicated by its input 'parentPhysLimb' and 'childPhysLimb'. This function is used so that the phys 
 * bones do not exceed its horizontal limit to prevent unwanted flapping behavior.
 * 
 * Regarding inward direction of the phys bone, whether the inward direction limit should be applied or not is indicated 
 * with the 'limitInward' argument. When this is '1', then the 'outwardDir' is used as reference to push the phys bone 
 * that is going inward too much.
 *
 * This function is a manual fix/adjustment of the physics system that sometimes rotate or bend bones in extreme or 
 * unwanted directions during some animations that have severe movement of the player's limbs.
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
PLAYER_VPHYS_IMPORT(void PhysChain_ApplyBoneRotationLimit(PhysLimb* parentPhysLimb, PhysLimb* childPhysLimb, \
    Vec3f outwardDir, Vec3f downAxis, u8 limitInward, s16 maxUpwardRotLim))


/**
 * @brief Apply inward and upward rotation limits to target physics chain.
 *
 * Process the segments from the pinned anchor end of the phys chain. The root-to-anchor bone is excluded.
 *
 * The first numTopBonesWithNoInwardRot segments receive inward restriction and the upper-chain angle limit. 
 * Remaining lower half of the chain's phys limbs use the lower-chain angle limit.
 *
 * Supply valid normalized outward and down directions. Phys limbs following the pinned phys limb must be movable.
 *
 * @param gPhysLimbs    Array of physics limb pointers
 * @param physChain     Phys chain of phys limbs being corrected with rotation limits
 * @param outwardDir    Direction considered outward for this chain
 * @param downAxis      Physics object's downward direction
 * @param rotLimits     Current rotation-limit settings
 */
PLAYER_VPHYS_IMPORT(void PhysChain_ApplyChainRotationLimits(PhysLimb* gPhysLimbs[], const PhysLimbChain* physChain, \
    Vec3f outwardDir, Vec3f downAxis, const PhysChainRotationSettings* rotLimits))


/***********************************************************************

	3. Physics Collision System (physics_collision)

***********************************************************************/

/* 
==================
    Structs
==================
*/

// Player limb-local configuration for a sphere collider.
typedef struct {
    Vec3f localOffset;
    f32 tempRadius;
} PhysSphereSettings;


// State of a world-space sphere collider attached to a player limb.
typedef struct {
    Vec3f center;
    f32 radius;
    PhysSphereSettings settings;
    u8 enabled;
} PhysSphereCollider;


// Controls how a sphere collider reacts to player animation and state conditions.
typedef enum {
    PHYS_COLLIDER_CONSTANT,             // Always enabled and uses default settings
    PHYS_COLLIDER_APPEAR_WHEN,          // Collider will only appear in certain condition
    PHYS_COLLIDER_DISAPPEAR_WHEN,       // Collider will disappear in certain conditions
    PHYS_COLLIDER_SWITCH_SETTINGS_WHEN  // Collider settings will switch based on current condition
} PhysColliderBehavior;


// Wrapper that tests whether a player animation or state is active.
typedef struct {
    u8 (*customCheck)(Player* player);  // Store boolean function that checks if specified animation or state is true
} PhysColliderCondition;


// Pairs a gameplay condition (more specifically player's animation) with alternate sphere collider settings.
typedef struct {
    PhysSphereSettings* settings;
    PhysColliderCondition* condition;
} PhysSphereAltSettingsAndCondition;


// Binds a sphere collider to a player skeleton limb and its conditional rules.
typedef struct {
    PhysSphereCollider* collider;
    int limbIndex;

    PhysColliderBehavior behavior;      // Determine what kind of collider this would be

    PhysSphereSettings* defaultSettings;
    PhysSphereAltSettingsAndCondition* altSettingsAndConditions;    // Array of pairs of collider setting and condition
    int altSettingsAndConditionsCount;
} PhysSphereColliderEntry;


// Capsule collider formed by two endpoint spheres.
typedef struct {
    // Two endpoint sphere colliders making up capsule collider
    PhysSphereCollider endpoints[2];

    // Measurements based on these endpoint sphere colliders
    Vec3f axis;             // Direction and distance vector from starting endpoint[0]'s center to ending endpoint[1]'s 
                            // center
    f32 radiusDifference;   // Endpoint[1]'s radius minus endpoint[0]'s radius
    f32 maxRadius;          // Larger of the two endpoints' radius
} PhysCapsuleCollider;


/* 
==================
    Functions
==================
*/

/**
 * @brief Push target phys limb out of a sphere collider in the direction of the sphere collider's center to phys limb's 
 *        current position inside the collider.
 * 
 * This function finds the direction from the sphere collider's center to the target phys limb's position if said phys 
 * limb is inside the collider. Afterward, the phys limb is pushed out in that direction so that it is on the surface. 
 * 
 * @param targetPhysLimb    Phys limb that is to be pushed out of target collider
 * @param targetCollider    Collider that the target phys limb needs to be pushed out of
 */
PLAYER_VPHYS_IMPORT(void PhysCol_SolveCollision(PhysLimb* limb, PhysSphereCollider* collider))


/**
 * @brief Push target phys limb out of the capsule collider in the direction of the capsule's inside to the phys limb's 
 *        current position inside the collider.
 * 
 * This function finds the direction from the capsule collider's center to the target phys limb's position if said phys 
 * limb is inside the collider. Afterward, the phys limb is pushed out in that direction so that it is on the surface. 
 * 
 * @param physLimb      Target phys limb to be pushed out of collider
 * @param sphereColA    First endpoint of capsule collider
 * @param sphereColB    Second endpoint of capsule collider 
 */
PLAYER_VPHYS_IMPORT(void PhysCol_SolveCapsuleFromSpheres(PhysLimb* limb, PhysSphereCollider* sphereA, \
    PhysSphereCollider* sphereB))


/**
 * @brief Update capsule collider's metrics from its endpoint spheres.
 *
 * Take an existing capsule collider and define its metrics with this function based on the current position and radius of 
 * each endpoint's sphere colliders.
 * 
 * Note: This should preferably be called after updating the endpoint sphere colliders' world position and radius before 
 *       running collision check every substep.
 * 
 * @param capsuleCollider   Target capsule collider to update
 * @param startEndpoint     Starting endpoint sphere collider of target capsule collider
 * @param endEndpoint       Ending endpoint sphere collider of target capsule collider
 */
PLAYER_VPHYS_IMPORT(void PhysCol_UpdateCapsule(PhysCapsuleCollider* capsuleCollider, PhysSphereCollider* startEndpoint, \
    PhysSphereCollider* endEndpoint))


/**
 * @brief Find the closest point along a given capsule collider to a target world position
 * 
 * This function projects the target position onto the line segment between the two sphere colliders' centers and clamps 
 * the result so the closest point remains between the two sphere colliders.
 * 
 * The function also interpolates the capsule's radius at that closest point. This allows the capsule with differently 
 * sized endpoint sphere colliders to be handled properly.
 * 
 * @param targetPos         Target world position 
 * @param capsuleCollider   Target capsule collider where the closest point is to be located in
 * @param colRadius         Output radius of the sphere collider at the closest point in capsule
 * 
 * @return  World position of the closest point to targetPos along the capsule collider's center line
 */
PLAYER_VPHYS_IMPORT(Vec3f PhysCol_FindClosestPointOnCapsule(Vec3f targetPos, PhysCapsuleCollider* capsuleCollider, \
    f32* colRadius))


/**
 * @brief Calculate the deepest depth between a target position and any of the colliders.
 *
 * This function checks a target position against every capsule collider used by the overcoat.
 *
 * For each collider, the function finds a point along the collider that is closest to the target position and calculates 
 * the collider radius at that point. It then calculates how deep the target position is inside the collider. This 
 * includes the target's own collision radius. 
 *
 * @param targetPos         Target world position being checked
 * @param pointRadius       Collision radius of target point/position
 * @param capsulesCols      Array of capsule colliders
 * @param capsuleColCount   Number of capsule colliders
 * @param contactColCenter  Output center position of the deepest collider contact.
 * @param contactColRadius  Output combined collider and target radius of the deepest contact.
 *
 * @return Deepest overlap depth found among all body colliders.
 */
PLAYER_VPHYS_IMPORT(f32 PhysCol_GroupContact(Vec3f targetPos, f32 pointRadius, PhysCapsuleCollider* capsulesCols, \
    int capsuleColCount, Vec3f* contactColCenter, f32* contactColRadius))


/**
 * @brief Check whether target position of phys limb is outside all of colliders
 *
 * The function determines that if a given given target position is inside even one of the colliders, then it cannot be 
 * outside of the group of colliders.
 *
 * @param targetPos			Target world position of phys limb being checked
 * @param pointRadius		Collision radius of target phys limb
 * @param capsuleCols		Array of capsule colliders
 * @param capsuleColCount	Number of capsule colliders
 * 
 * @return true if target position is outside of all colliders, otherwise false
 */
PLAYER_VPHYS_IMPORT(u8 PhysCol_GroupOutside(Vec3f targetPos, f32 pointRadius, PhysCapsuleCollider* capsuleCols, \
    int capsuleColCount))


/**
 * @brief Find safe exit position for phys limb from given group of colliders.
 * 
 * Estimate a distance beyond every given capsule, then use binary search to refine the safe exit position out of group 
 * of colliders.
 *
 * @param targetPos             Target phys limb's world position
 * @param physLimbDir			Direction along which a safe exit position for phys limb is searched
 * @param pointRadius			Collision radius of target phys limb
 * @param capsuleCols			Array of capsule colliders
 * @param capsuleColCount		Count of capsule colliders 
 * @param padding				Small extra distance added so exit doesn't sit on collider boundary
 * @param exitSearchSteps       Number of binary-search iterations.
 * @param exitPosition			Output position containing safe exit position for phys limb
 */
PLAYER_VPHYS_IMPORT(u8 PhysCol_GroupRayExit(Vec3f targetPos, Vec3f physLimbDir, f32 pointRadius, \
    PhysCapsuleCollider* capsulesCol, int capsuleColCount, f32 padding, int exitSearchSteps, Vec3f* exitPosition))


/**
 * @brief Initialize settings for a table of set-up sphere colliders.
 *
 * Uses default settings where available. For APPEAR_WHEN entries without defaults, uses the first alternative containing 
 * settings.
 *
 * Colliders remain disabled until the behavior runs. Colliders' center world positions and newly scaled radii are updated
 * separately.
 *
 * @param sphereColliderEntries Array of sphere collider entries
 * @param entryCount            Number of sphere collider entries
 */
PLAYER_VPHYS_IMPORT(void PhysCol_InitSphereColliderEntries(PhysSphereColliderEntry* sphereColliderEntries, \
    int entryCount))


/**
 * @brief Evaluate collider entries and apply their current settings and enabled states.
 *
 * Check alternative settings in array order and use the first match. Call after initialization and before updating the 
 * colliders' positions and radii in the 3d space.
 *
 * @param sphereColliderEntries Array of sphere collider entries.
 * @param entryCount            Number of entries.
 * @param player                Player actor
 */
PLAYER_VPHYS_IMPORT(void PhysCol_ApplySphereColliderEntries(PhysSphereColliderEntry* sphereColliderEntries, \
    int entryCount, Player* player))


/**
 * @brief Update the positions of sphere colliders attached to the current skeleton limb.
 *
 * The current matrix must belong to the indicated skeleton limb. Its position, rotation, and scale are applied to each 
 * collider's local offset.
 *
 * @param sphereColliderEntries Array of sphere collider entries
 * @param entryCount            Number of collider entries
 * @param limbIndex             Skeleton limb whose matrix is currently active
 */
PLAYER_VPHYS_IMPORT(void PhysCol_UpdateSphereCentersForLimb(PhysSphereColliderEntry* sphereColliderEntries, \
    int entryCount, int limbIndex))


/**
 * @brief Update sphere collider radii using their selected settings and a scale multiplier.
 *
 * @param sphereColliderEntries Array of collider entries
 * @param entryCount            Number of collider entries
 * @param colliderScale         Multiplier applied to each configured radius
 */
PLAYER_VPHYS_IMPORT(void PhysCol_UpdateSphereRadii(PhysSphereColliderEntry* sphereColliderEntries, int entryCount, \
    f32 colliderScale))


/**
 * @brief Build a list of capsule connections to use for the current frame.
 *
 * potentialPairs contains every possible connection between two sphere colliders, including connections involving colliders
 * that only appear during certain animations.
 *
 * This function checks each connection. If both endpoint spheres are enabled, their pointers are added to activePairs. If 
 * either endpoint is disabled, the connection is skipped.
 *
 * Evaluate the sphere collider entries before calling this function so their enabled flags reflect the current conditions.
 *
 * This function only selects connections. It does not update collider positions, radii, or the contents of 
 * PhysCapsuleCollider objects.
 *
 * @param potentialPairs       Array of every possible capsule connection
 * @param potentialPairCount   Number of possible connections
 * @param activePairs          Output array receiving enabled connections
 *
 * @return Number of active capsule pairs written to the output array
 */
PLAYER_VPHYS_IMPORT(s16 PhysCol_BuildActiveCapsulePairs(PhysSphereCollider* potentialPairs[][2], int potentialPairCount, \
    PhysSphereCollider* activePairs[][2]))


/**
 * @brief Normalizes a 3D direction vector in place if its length is above threshold.
 *
 * Scales input targetVec to unit length when its squared magnitude is at least zero. If the vector is too short 
 * to produce a reliable direction, input targetVec is left unchanged and 0 is returned.
 *
 * @param targetVec     Direction vector to normalize in place.
 *
 * @return 1 if input targetVec was normalized, or 0 if its squared length was below zero
 */
PLAYER_VPHYS_IMPORT(u8 PhysCol_NormalizeSubstepDirectionVec(Vec3f* targetVec))


/**
 * @brief Push a phys limb out of a group of capsule colliders.
 *
 * Find the deepest contact and try moving the limb away from that contact's center.
 *
 * If that position still overlaps another collider, search from the limb's original position in the outward and opposite
 * directions. Choose the closer successful exit, preferring outward when their distances are equal.
 *
 * If no usable direction can be calculated from the limb's current or previous position, use fallbackDirection. If that 
 * direction is also unusable, use upward.
 *
 * Pinned limbs remain unchanged. Only curr_pos is updated; prev_pos remains unchanged. If neither exit search succeeds,
 * the limb remains in its original position.
 *
 * @param physLimb          Phys limb being checked and corrected
 * @param capsuleCols       Array of capsule colliders updated for the current substep
 * @param capsuleColCount   Number of capsule colliders
 * @param fallbackDirection Backup push direction   (e.g. a physics object's forward axis)
 * @param exitSearchSteps   Number of binary-search iterations for each exit search
 */
PLAYER_VPHYS_IMPORT(void PhysCol_SolveColliderGroup(PhysLimb* physLimb, PhysCapsuleCollider* capsuleCols, \
    int capsuleColCount, Vec3f fallbackDirection, int exitSearchSteps))


/**
 * @brief Push the midpoint between two phys limbs out of a group of capsule colliders.
 *
 * Create a temporary phys limb using the average of the two limbs' current positions, previous positions, and collision
 * radii. Correct its position using PhysCol_SolveColliderGroup, then apply the resulting movement to the original limbs.
 *
 * When both limbs can move, each receives the full correction. When one is pinned, only the movable limb receives twice 
 * the correction, moving their midpoint by the required amount. If both are pinned, neither moves.
 *
 * Only current positions are updated. Previous positions remain unchanged. Checking the midpoint does not guarantee that
 * the entire segment is outside the colliders.
 *
 * @param physLimb_a        First phys limb
 * @param physLimb_b        Second phys limb
 * @param capsuleCols       Array of capsule colliders updated for the current substep
 * @param capsuleColCount   Number of capsule colliders
 * @param fallbackDirection Backup push direction passed to PhysCol_SolveColliderGroup
 * @param exitSearchSteps   Number of binary-search iterations for each exit search
 */
PLAYER_VPHYS_IMPORT(void PhysCol_SolveMidpointGroup(PhysLimb* physLimb_a, PhysLimb* physLimb_b, \
    PhysCapsuleCollider* capsuleCols, int capsuleColCount, Vec3f fallbackDirection, int exitSearchSteps))


/***********************************************************************

	4. Physics System using Verlet Integration and MM Skeleton (physics_simulation)

***********************************************************************/

/* 
==================
    Structs
==================
*/

// Struct that describes which two phys limbs are connected sideways and how far apart they
// can stretch (used for overcoat in Jackie's cadet model, specifically)
typedef struct {
    s16 limbA;          // Index of first phys limb (e.g. left limb of horizontal cloth)
    s16 limbB;          // Index of second phys limb (e.g. right phys limb of horizontal cloth)
    f32 maxDistance;    // Max allowed distance between the two phys limb endpoints (max stretch)
} PhysSideConnection;


// Struct that helps with substep calculations by keeping track of previous interpolated 
// directional axes from current substep between the directional axes orientation at 2 frames
typedef struct {
    Vec3f prevForward;  // Forward directional axis of previous substep (or frame)
    Vec3f prevDown;     // Down directional axis of previous substep (or frame)
    f32 prevScale;      // Previous scale (from actor's scale); useful when actor's changing size
    s16 prevYaw;        // Actor's y rotation (in binary angles) at previous substep (or frame)
    u8 ready;           // Previous frame exists in current scene
} PhysSimHistory;


// Given info regarding a physics object to simulate their behavior in a current frame.
typedef struct {
    /* Phys limbs, phys bones, and phys chains being simulated in frame */
    PhysLimb** physlimbs;   // Phys obj actor's (e.g. overcoat) array of phys limb pointers 
    PhysBone** physbones;   // Phys obj actor's array of phys bone pointers
    const PhysLimbChain* physchains;    // Phys obj actor's phys chain array
    const PhysChainRotationSettings* rotLimits;     // Upper and lower rotation angles of chains
    s16 limbCount;      // Number of phys limb entries
    s16 boneCount;      // Number of phys bone entries
    s16 chainCount;     // Number of phys chain entries
    s16 rootIndex;      // Index of the shared pinned root phys limb the chains are connected to
    /* Iterative calculations for correction/accuracy of physics (w/ provided limbs, bones, & chains) */
    s16 substeps;           // How many substeps between prev frame and current frame
    s16 iterBudget;         // Requested number of constraint checks for 1 whole frame
    s16 exitSearchSteps;    // How many checks for finding position that is pushed out of colliders
    s16 maxYaw;     // Max y-rot of player's turn that Verlet will handle in one frame (in binary angle)
    /* Data for physics calculations for current frame */
    Vec3f force;    // Force being applied to physics object
    Vec3f velocity; // Current velocity of player (based on their movement in world)
    PhysDirectionFrame axes;    // Phys obj's current frame's forward, left, and down directions in world
    u8 axesReady;   // Direction axes ready set up and ready to be used
    f32 scale;      // Phys obj actor's current scale (based on player's scale)
    s16 yaw;        // Phys obj actor's current y rotation (in binary angles)
    Vec3f* prevPins;    // World positions of pinned limbs in previous frame
    Vec3f* targetPins;  // Intended world positions of pinned limbs by end of current frame
    f32* targetLengths; // Array of fixed length of each phys bone
    Vec3f* outwardDirs; // Outward direction per phys chain
    u8* outwardReady;   // Array of flag values per phys chain
    /* Interpolation behavior of colliders (keep note of radii and center positions) */
    PhysSphereCollider** interpolated;      // Pointers to live sphere colliders for substeps
    PhysSphereCollider* prevSpheres;        // Saved sphere states from previous completed frame
    PhysSphereCollider* targetSpheres;      // Intended sphere collider states by end of current frame
    int interpolatedCount;                  // Num of entries in eaach of 3 sphere arrays above
    PhysSphereCollider* (*capsulePairs)[2]; // Active capsule colliders (w/ pair of sphere colliders)
    PhysCapsuleCollider* preparedCapsules;  // Current frame's capsule colliders being worked with
    int capsuleCount;                       // Num of active capsule colliders
    /* Sideway connections in phys obj (e.g. cloth in overcoat) */
    const PhysSideConnection* connections;  // Array of PhysSideConnection entries
    int connectionCount;                    // Num of entries in connections
} PhysSimFrame;


/* 
==================
    Functions
==================
*/

/**
 * @brief Advances a physics object's Verlet simulation by one frame across substeps.
 *
 * Divides the frame into physSimFrame's substeps intervals (defaulting to 1 if <= 0) and interpolates actor scale, 
 * sphere/capsule colliders, reference axes, bone lengths, and pinned limb positions between physSimHistory and the
 * current frame's target state.
 *
 * Per-frame pipeline:
 * 1. Seeds previous-frame state from the current targets when physSimHistory->ready is 0.
 * 2. Clamps excess yaw turns beyond physSimFrame's maxYaw by rigidly rotating previous positions, colliders, and 
 *    reference axes around the root limb so sudden player snaps do not inject artificial Verlet velocity.
 * 3. For each substep: interpolates scale, colliders, capsules, axes, bone lengths, and pinned limbs. Integrates 
 *    unpinned limbs with Verlet_LimbUpdatePosSubstep. Runs distributed relaxation passes (bone lengths, sideways 
 *    cloth ties, chain rotation limits, limb and midpoint capsule collisions). Runs a final limb collision pass. 
 *    By the end of this step, recomputes limb velocities from corrected positions.
 * 4. Restores exact end-of-frame targets and commits current colliders, axes, scale, and yaw into physSimHistory with 
 *    ready = 1.
 *
 * @param physSimFrame      Current frame's physics arrays, settings, scratch buffers, and live limb/bone/collider pointers.
 * @param physSimHistory    Previous-frame axes, scale, yaw, and readiness flag persisted across frames.
 */
PLAYER_VPHYS_IMPORT(void PhysSim_SolveFrame(PhysSimFrame* physSimFrame, PhysSimHistory* physSimHistory))


/***********************************************************************

	5. Physics Skeleton Manipulation System (physics_skeleton)

***********************************************************************/

/* 
==================
    Enum
==================
*/

// Determine how to rotate the phys bone at the chain's first pinned phys limb.
// This joint controls the phys bone connecting the pinned limb to the first unpinned limb.
typedef enum {
    PHYS_FIRST_BONE_ROTATE_XY,          // Find bone's's X and Y rotation at pinned limb to unpinned limb. Set its Z 
                                        // rotation to 0.
    PHYS_FIRST_BONE_ROTATE_FROM_PINNED  // Use existing RotateFromPinned calculation to rotate phys bone from its default 
                                        // direction toward the first unpinned limb's calculated next position
} PhysFirstBoneRotation;


/* 
==================
    Functions
==================
*/

/**
 * @brief Place the physics actor at its starting attachment position and initialize its skeleton root.
 *
 * The caller supplies the attachment's world position available during actor initialization. The physics object's actor 
 * inherits the player's shape and world rotations. Its skeleton starts with the supplied position in the root position 
 * entry and zero rotation in the root rotation entry.
 *
 * @param physActor         Physics object actor that owns the physics skeleton
 * @param playerActor       Player actor whose shape and world rotations are copied
 * @param initialWorldPos   Initial world position chosen for the physics object's attachment
 * @param jointTable        Physics object actor's skeleton's joint table
 * @param rootPosIndex      Joint table index that stores the skeleton's root position
 * @param rootRotIndex      Joint table index that stores the skeleton's root rotation
 */
PLAYER_VPHYS_IMPORT(void PhysSkel_InitRootPose(Actor* physActor, const Actor* playerActor, Vec3f initialWorldPos, \
    Vec3s jointTable[], s16 rootPosIndex, s16 rootRotIndex))


/**
 * @brief Update physics object's skeleton joint rotations from current positions of its simulated phys limbs.
 *
 * The actor sets its skeleton root rotation on one of the player's limbs before calling this function. That root 
 * rotation and the actor's shape rotation establish the starting orientation for every chain.
 *
 * @param actorShapeRot     Physics object's shape rotation in world space.
 * @param jointTable        Skeleton joint table containing root rotation and joints that phys bones will rotate.
 * @param rootRotIndex      Index of root rotation in physics object's jointTable.
 * @param physBones         Phys bones for the entire physics object.
 * @param physChains        Phys chains for this physics object.
 * @param chainCount        Number of entries in chains.
 * @param firstBoneRotation Calculation used at the pinned limb of each chain.
 */
PLAYER_VPHYS_IMPORT(void PhysSkel_RotateJoints(Vec3s actorShapeRot, Vec3s jointTable[], s16 rootRotIndex, \
    PhysBone* physBones[], const PhysLimbChain physChains[], int chainCount, PhysFirstBoneRotation firstBoneRotation))


/***********************************************************************

	6. Physics Object System (physics_object)

***********************************************************************/

/* 
==================
    Structs
==================
*/

// Reset status for phys chains of physics object
typedef enum {
    PHYS_RESET_NONE = 0,    // No reset requested
    PHYS_RESET_SOFT = 1,    // Normal reset (colliders & sideways limits still run)
    PHYS_RESET_HARD = 2     // Hard reset (ignores colliders & sideways limits on the reset frame)
} PhysResetMode;

// Status that indicates if the physics chains of the physics object was successfull rebuilt. In this version, this is
// just used to let the codebase know when to change the reset and rotation angle limit for a physics object's phys chains.
typedef enum {
    PHYS_OBJECT_FRAME_SKIPPED,			// Chain shape could not be rebuilt. Retry on a later draw.
    PHYS_OBJECT_FRAME_SOLVED,			// Solved using the existing chain shape.
    PHYS_OBJECT_FRAME_RESET_AND_SOLVED	// Changed the chain shape, then solved the frame.
} PhysObjectFrameResult;


// Common setting retained in all frames for same physics object
typedef struct {
	/* Phys chain(s) associated with physics object */
    const PhysLimbChain* chains;    // Phys chains associated with phys object
    s16 chainCount;                 // Number of phys chains associated with this phys object
    /* Limb information of physics object */
    const Vec3s* defaultJointPos;   // Default offset from each phys limb's parent
    s16 limbCount;                  // Number of phys limbs, including the shared root
    s16 rootLimb;                   // Root index in physLimbs and bodyPartsPos
	/* Phys bone of physics object */
	s16 boneCount;					// Number of phys bones in object
    /* Joint table data of physics object */
    s16 rootPosIndex;               // Skeleton joint table entry for root position
    s16 rootRotIndex;               // Skeleton joint table entry for root rotation
    /* Base weight and collision */
    f32 baseMass;                   // Starting mass used by PhysChain_InitChain
    f32 collisionRadius;            // Collision radius assigned to the phys limbs
	/* Substep calculations */
	s16 substeps;					// Number of simulation substeps per frame
	s16 iterBudget;					// Constraint iterations to distribute across those substeps
	s16 exitSearchSteps;			// Number of search steps used to push phys limb out of colliders
	/* Verlet helper settings */
	f32 maxYawDegrees;				// Max y-degree turn (in degrees) to help Verlet simulation of phys obj
    /* Player skeleton limb this physics object is attached to */
    s16 playerAttachmentLimb;       // Player skeleton limb this physics object attaches to during draw
    /* Convert captured player limb rotation into the attachment's root rotation */
    s32 rootXOffset;                // Binary-angle offset added to the captured limb's Z rotation
    u8 negateRootZ;                 // Negate the captured limb's X rotation when assigning root Z
    /* Convert simulated limb positions into joint rotations */
    PhysFirstBoneRotation firstBoneRotation;    // How to rotate the first bone of each chain
    f32 gravity;                    // Gravity setting for phys object
    /* Force applied during the standard pose update */
    u8 solveOnResetFrame;           // Whether to try solving on same draw in frame that collapses the limbs
    /* Rotation settings selected for this physics object */
    const PhysChainRotationPreset* defaultRotation;         // Used when no condition matches
    const PhysChainRotationPresetEntry* rotationEntries;    // Ordered checks paired with presets
    int rotationEntryCount;                                 // Number of rotation entries to check
} PhysObjectDef;


// Physics state and working data for one instance of a physics model.
typedef struct {
	/* Common phys obj setting across all frames */
    const PhysObjectDef* def;                   // Common setting used by phys object
	/* Position at current frame */
    PhysLimb** physLimbs;                       // Array of pointers to this phys object's phys limbs
    PhysBone** physBones;                       // Array of pointers to this object's phys bones
    Vec3f* bodyPartsPos;                        // World positions indexed by phys limb
	/* Previous frame data */
	PhysSimHistory simHistory;                  // Previous frame values used by the solver
    /* Reset at next frame? */
    u8 needsReset;              // Holds a PhysResetMode (0 = none, 1 = soft, 2 = hard)
    u8 pendingHardReset;        // Latched until the reset frame actually solves
	/* Rotation and positioning helper */
    PhysAttachmentPose attachment;              // Latest pose captured from the selected player limb
    PhysChainActorRotationSettings rotLimits;   // Currently selected reset angle and rotation limits
    /* Pinned phys limbs' movement */
	Vec3f* prevPins;							// Pinned limbs' world positions from previous frame
	Vec3f* targetPins;							// Pinned limbs' target world positions at current frame
	/* Phys bone length */
	f32* targetLengths;							// Target length of each phys bone
	/* Outward directions for phys chains */
	Vec3f* outwardDirs;                    		// Outward direction of each chain for current substep
	u8* outwardReady;                      		// Whether each chain has a usable outward direction
	/* Physics colliders for phys limbs */
	PhysCapsuleCollider* preparedCapsules; 		// Capsule pos and size calculated for the current substep
	/* Sphere colliders that move between the previous and current frames */
    PhysSphereCollider** interpolated;          // Pointers to the live spheres updated each substep
    PhysSphereCollider* prevSpheres;            // Center and radius of each sphere at the end of the previous frame
    PhysSphereCollider* targetSpheres;          // Center and radius each sphere should reach this frame
    int interpolatedCount;                      // Number of spheres in each of the three arrays above
    /* Sideways connections between neighboring phys chains */
    const PhysSideConnection* connections;      // Limb pairs used for sideways limits and midpoint collisions
    int connectionCount;                        // Number of pairs in connections
    /* Sphere colliders and potential capsule pairs supplied by this physics object */
    PhysSphereColliderEntry* colliderEntries;   // Sphere collider entries used by this object
    int colliderEntryCount;                     // Number of entries in colliderEntries
    PhysSphereCollider* (*potentialPairs)[2];   // Each row contains the two sphere endpoints of a capsule
    int potentialPairCount;                     // Number of rows in potentialPairs
} PhysObject;


/* 
==================
    Functions
==================
*/

/**
 * @brief Rebuild the phys obj's phys chains using its captured attachment axes and selected reset angle.
 *
 * This function is to be called after the pinned limbs have been positioned for the current frame. If the attachment 
 * axes are unavailable, the caller can retry on a later draw.
 *
 * @param physObj   Physics object whose phys chains should be rebuilt
 * @param scale     Current scale used to place the object's phys limbs
 * 
 * @return 1 if all chains were reset successfully, or 0 otherwise
 */
PLAYER_VPHYS_IMPORT(u8 PhysObject_TryResetShape(PhysObject* physObj, f32 scale))


/**
 * @brief Connect the physics object's limb and bone pointer tables to the actor's storage.
 *
 * For each physics index, store the address of the corresponding limb or bone in the object's pointer table. Call after
 * assigning def, physLimbs, and physBones on the physics object and before calling PhysObject_Init.
 *
 * @param physObj  Physics object with writable phys limb and phys bone pointer tables. Each table must have
 *                 room for the corresponding count in PhysObjectDef.
 * @param limbs    Actor-owned array containing at least def->limbCount physics limbs
 * @param bones    Actor-owned array containing at least def->boneCount physics bones
 */
PLAYER_VPHYS_IMPORT(void PhysObject_BindLimbsAndBones(PhysObject* physObj, PhysLimb limbs[], PhysBone bones[]))


/**
 * @brief Set up the sideways connections between neighboring phys chains of a physics object.
 *
 * Each connection joins two phys limbs in the same row of neighboring chains. Their positions in the
 * default pose determine how far apart they can stretch, with more stretch allowed toward the bottom
 * of the chains.
 *
 * Distances are stored at the model's original size. PhysSim_SolveFrame applies the actor's scale
 * when solving the sideways distance limit at each substep.
 *
 * Call after PhysObject_Init so that every phys limb has its default_jointPos assigned.
 *
 * @param physObj           Physics object whose phys chains and phys limbs are already initialized
 * @param connections       Actor-owned array that will store the sideways connections
 * @param maxConnections    Maximum number of entries that fit in connections
 * @param sideRowCount      Max number of unpinned rows to connect per chain pair (or 0 to use all shared rows)
 * @param baseSlack         Base extra stretch allowed on every sideways connection
 * @param rowSlack          Extra stretch added for each row moving down the chains
 * @param wrapAround        Set to 1 to connect the last chain back to the first (closed skirt), or 0 to leave
 *                          an opening between them (open coat)
 *
 * @return Number of sideways connections written to connections
 */
PLAYER_VPHYS_IMPORT(s16 PhysObject_InitSideConnections(PhysObject* physObj, PhysSideConnection connections[], \
    s16 maxConnections, s16 sideRowCount, f32 baseSlack, f32 rowSlack, u8 wrapAround))

/**
 * @brief Initialize the physics object's skeleton root, phys limbs, and phys bones.
 *
 * Call after assigning the object's model definition and arrays, setting the actor's scale, and initializing the 
 * skeleton and the player's physics state.
 *
 * @param physObj           Physics object with its definition and arrays assigned
 * @param physActor         Actor that owns the physics skeleton
 * @param playerActor       Player actor whose starting rotations the object inherits
 * @param jointTable        Joint table of the physics object's skeleton
 * @param initialWorldPos   Starting world position chosen for the attachment
 * @param pinnedVelocity    Initial velocity assigned to the pinned phys limbs
 */
PLAYER_VPHYS_IMPORT(void PhysObject_Init(PhysObject* physObj, Actor* physActor, const Actor* playerActor, \
    Vec3s jointTable[], Vec3f initialWorldPos, Vec3f pinnedVelocity))


/**
 * @brief Solve one physics frame after the actor has positioned its pinned limbs.
 *
 * Call after positioning the pinned limbs and preparing the active capsule pairs.  If there is no previous physics 
 * frame, rebuild the chains before running the solve.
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
PLAYER_VPHYS_IMPORT(PhysObjectFrameResult PhysObject_SolveFrame(PhysObject* physObj, const Actor* physActor, \
    Vec3f force, Vec3f velocity, PhysSphereCollider* capsulePairs[][2], int capsuleCount))


/**
 * @brief Update the physics object's limb positions using the captured player limb pose.
 *
 * If a reset was requested, reinitialize the player's measured movement and collapse the physics limbs to the attachment 
 * position. The model's solveOnResetFrame setting determines whether to continue solving on this draw or wait until the
 * next one.
 *
 * For a draw that proceeds, convert the captured player limb rotation into the rotation used by the physics object's 
 * skeleton root. Position the root and pinned limbs, prepare the active colliders, and solve the physics chains for the 
 * frame.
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
PLAYER_VPHYS_IMPORT(PhysObjectFrameResult PhysObject_UpdateBodyPartsPos(PhysObject* physObj, Actor* physActor, \
    Player* player, PhysPlayer* physPlayer, Vec3s jointTable[], s32 rootXOffset, u8 negateRootZ, Vec3f force, \
    PhysSphereCollider* activePairs[][2]))


/**
 * @brief Position the physics object's root and pinned limb of chains for the current frame's draw.
 *
 * Save the previous limb positions before moving the root or pinned limbs. The solver uses the previous and current 
 * pinned positions to move the anchors across its substeps.
 *
 * @param physObj       Physics object with its attachment pose captured for this draw
 * @param physActor     Actor that owns the physics skeleton
 * @param playerActor   Player actor providing the current scale and shape rotation
 * @param jointTable    Joint table of physics object's skeleton
 * @param rootJointRot  Rotation calculated for this model's skeleton root
 */
PLAYER_VPHYS_IMPORT(void PhysObject_PreparePinnedPose(PhysObject* physObj, Actor* physActor, const Actor* playerActor, \
    Vec3s jointTable[], Vec3s rootJointRot))


/**
 * @brief Save the world position, rotation, and directional axes of the player limb that this physics object attaches to.
 *
 * Call from Player_PostLimbDrawGameplay when the selected player limb is drawn.
 *
 * @param physObj   Physics object attached to the selected player limb
 * @param limbMtx   Current matrix of that player limb
 */
PLAYER_VPHYS_IMPORT(void PhysObject_CaptureAttachment(PhysObject* physObj, MtxF* limbMtx))


/**
 * @brief Select the reset angle and chain rotation limits for this physics object.
 *
 * @param physObj           Physics object receiving the selected settings
 * @param player            Player passed to the model's animation checks
 * @param allowAlternatives Whether conditional and pending presets apply in the current form
 * @param pendingPreset     Preset from a pending actor event, or NULL for ordinary selection
 */
PLAYER_VPHYS_IMPORT(void PhysObject_UpdateRotationSettings(PhysObject* physObj, Player* player, u8 allowAlternatives, \
    const PhysChainRotationPreset* pendingPreset))


/**
 * @brief Update sphere colliders attached to the player limb being drawn and capture the attachment pose when this is
 *        the physics object's selected player limb.
 *
 * Call from Player_PostLimbDrawGameplay while the current matrix belongs to limbIndex.
 *
 * @param physObj   Physics object whose colliders and attachment pose are being updated
 * @param limbIndex Index of the player skeleton limb currently being drawn
 */
PLAYER_VPHYS_IMPORT(void PhysObject_OnPlayerLimbDraw(PhysObject* physObj, s32 limbIndex))


/**
 * @brief Update an attached physics object's phys limb positions and skeleton joint rotations.
 *
 * Call once per eligible, unpaused draw (frame) after the player's limb draw hooks have captured the attachment pose 
 * and collider positions. Measure the player's movement, calculate the net force, and update the physics limbs using
 * this model's root rotation settings.
 *
 * Once the physics update produces a pose, rotate each chain's skeleton joints from its simulated bone positions.
 * The caller can then draw the skeleton using the joint table.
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
PLAYER_VPHYS_IMPORT(PhysObjectFrameResult PhysObject_UpdatePose(PhysObject* physObj, Actor* physActor, Player* player, \
    PhysPlayer* physPlayer, Vec3s jointTable[], PhysSphereCollider* activePairs[][2]))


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
PLAYER_VPHYS_IMPORT(s16 PhysObject_PrepareColliders(PhysObject* physObj, f32 colliderScale, \
    PhysSphereCollider* activePairs[][2]))


/***********************************************************************

	7. Custom Math Functions (customMath)

***********************************************************************/

/* 
==================
    Functions
==================
*/

/**
 * @brief Computes the dot product of two 3D float vectors.
 *
 * Calculates (a.x * b.x) + (a.y * b.y) + (a.z * b.z). When both inputs are unit-length vectors, the result equals 
 * the cosine of the angle between them.
 *
 * @param a     First input vector.
 * @param b     Second input vector.
 *
 * @return      Scalar dot product of vec 'a' and vec 'b'
 */
PLAYER_VPHYS_IMPORT(f32 CustomMath_Vec3f_Dot(Vec3f* a, Vec3f* b))


/**
 * @brief Normalizes a 3D float vector to unit length.
 *
 * Divides each component of src by its Euclidean magnitude and writes the resulting unit vector to dest vector. 
 * If src vector has zero length, then dest is set to { 0.0f, 0.0f, 0.0f } to avoid division by zero.
 *
 * @param src   Input vector to normalize.
 * @param dest  Output unit vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_Normalize(Vec3f* src, Vec3f* dest))


/**
 * @brief Clamps a float value to the inclusive range [min, max].
 *
 * Returns min if input value is less than the designated min . 
 * Returns max if input value is greater than the designated max.
 *
 * @param value Input value to clamp.
 * @param min   Lower bound (inclusive).
 * @param max   Upper bound (inclusive).
 *
 * @return      Clamped value within the range of input min and input max.
 */
PLAYER_VPHYS_IMPORT(f32 CustomMath_Clamp(f32 value, f32 min, f32 max))


/**
 * @brief Linearly interpolates between two 3D float vectors.
 *
 * Computes dest = pointA + (pointB - pointA) * t component-wise.
 * At t = 0.0f, the result equals point. At t = 1.0f, the result equals point B.
 * Values of 't' outside the range from 0.0f to 1.0f are not clamped and will extrapolate.
 *
 * @param pointA    Starting vector (t = 0.0f)
 * @param pointB    Ending vector (t = 1.0f)
 * @param t         Interpolation factor
 * @param dest      Output interpolated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_Lerp(Vec3f* pointA, Vec3f* pointB, f32 t, Vec3f* dest))


/**
 * @brief Converts a 3D s16 vector to a Vec3f and scales it uniformly.
 *
 * Convert integer skeleton joint offsets (Vec3s) into world-space float offsets (Vec3f) scaled by an actor's 
 * scale factor without modifying the target input s16 vector.
 *
 * @param target    Input s16 vector to convert and scale
 * @param scale     Uniform scale multiplier applied to each component
 * @param dest      Output scaled float vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3s_Scale_ToVec3f(Vec3s* target, f32 scale, Vec3f* dest))


/**
 * @brief Rotates a 3D s16 vector around the X axis by a 16-bit binary angle
 *
 * Applies a standard right-handed X-axis (pitch) rotation in the YZ plane and cast in s16 while leaving the X 
 * component unchanged.
 *
 * @param src       Input vector to rotate.
 * @param rotAngle  Rotation angle around the X axis in 16-bit binary angles
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3s_RotateByX(Vec3s* src, s16 rotAngle, Vec3s* dest))


/**
 * @brief Rotates a 3D float vector around the Y axis by a 16-bit binary angle.
 *
 * Applies a standard right-handed Y-axis (yaw) rotation in the XZ plane and cast in s16 while leaving the Y 
 * component unchanged.
 *
 * @param src       Input vector to rotate
 * @param rotAngle  Rotation angle around the Y axis in 16-bit binary angles
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3s_RotateByY(Vec3s* src, s16 rotAngle, Vec3s* dest))


/**
 * @brief Rotates a 3D s16 vector around the Z axis by a 16-bit binary angle.
 *
 * Applies a standard right-handed Z-axis rotation in the XY plane and cast in s16 while leaving the Z component
 * unchanged.
 *
 * @param src       Input s16 vector to rotate
 * @param rotAngle  Rotation angle around the Z axis in 16-bit binary angles
 * @param dest      Output rotated s16 vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3s_RotateByZ(Vec3s* src, s16 rotAngle, Vec3s* dest))


/**
 * @brief Rotates a 3D s16 vector by Euler binary angles in Y -> X -> Z order.
 *
 * Applies rotations sequentially around the Y axis, then the X axis, and finally the Z axis using Majora's Mask's
 * 16-bit binary angles. Note that this follows YXZ order (unlike CustomMath_Vec3f_Rotate, which applies XYZ order).
 *
 * @param src           Input s16 vector to rotate
 * @param rotAngle      Euler rotation angles (x, y, z) in 16-bit binary angles
 * @param dest          Output rotated s16 vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3s_Rotate(Vec3s* src, Vec3s* rotAngle, Vec3s* dest))


/**
 * @brief Rotates a 3D float vector around the X axis by a 16-bit binary angle
 *
 * Applies a standard right-handed X-axis (pitch) rotation in the YZ plane while leaving the X component unchanged.
 *
 * @param src       Input vector to rotate.
 * @param rotAngle  Rotation angle around the X axis in 16-bit binary angles
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_RotateByX(Vec3f* src, s16 rotAngle, Vec3f* dest))


/**
 * @brief Rotates a 3D float vector around the Y axis by a 16-bit binary angle.
 *
 * Applies a standard right-handed Y-axis (yaw) rotation in the XZ plane while leaving the Y component unchanged.
 *
 * @param src       Input vector to rotate
 * @param rotAngle  Rotation angle around the Y axis in 16-bit binary angles
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_RotateByY(Vec3f* src, s16 rotAngle, Vec3f* dest))


/**
 * @brief Rotates a 3D float vector around the Z axis by a 16-bit binary angle.
 *
 * Applies a standard right-handed Z-axis rotation in the XY plane while leaving the Z component unchanged.
 *
 * @param src       Input vector to rotate
 * @param rotAngle  Rotation angle around the Z axis in 16-bit binary angles (binangs)
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_RotateByZ(Vec3f* src, s16 rotAngle, Vec3f* dest))


/**
 * @brief Rotates a 3D float vector by Euler binary angles in X -> Y -> Z order.
 *
 * Applies rotations sequentially around the X axis, then the Y axis, and finally the Z axis using Majora's Mask's 
 * 16-bit binary angles
 *
 * @param src       Input vector to rotate.
 * @param rotAngle  Euler rotation angles (x, y, z) in 16-bit binary angles.
 * @param dest      Output rotated vector
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_Rotate(Vec3f* src, Vec3s* rotAngle, Vec3f* dest))


/**
 * @brief Transforms a world-space direction vector into a matrix's local space
 *
 * Multiplies 'worldDir' by the transpose of a given matrix's upperleft 3x3 rotation block, ignoring 
 * translation. Using the transpose avoids a full matrix inversion when the matrix represents a pure rotation.
 *
 * @param matrix    Transform matrix whose upperleft 3x3 is orthonormal (pure rotation, no scale or shear)
 * @param worldDir  Direction vector in world space.
 * @param localDir  Output direction vector in a given matrix's local space.
 */
PLAYER_VPHYS_IMPORT(void CustomMath_Vec3f_InverseTransformDirection(MtxF* matrix, Vec3f* worldDir, Vec3f* localDir))


/**
 * @brief Converts an angle in degrees to a 16-bit N64 binary angle
 *
 * Scales degrees into Majora's Mask's signed 16-bit angle format, where 180.0f degrees maps to 32768 (0x8000) 
 * and a full 360-degree rotation wraps cleanly around the s16 range (from -32768 to 32767)
 *
 * @param degrees   Angle in degrees
 *
 * @return Equivalent 16-bit signed binary angle
 */
PLAYER_VPHYS_IMPORT(s16 CustomMath_DegreeToBinaryAngle(f32 degrees))


/**
 * @brief Normalize a direction vector if it is long enough.
 *
 * Note: Leave the vector unchanged if its squared length is below 0.00000001f.
 *
 * @param targetVec Direction vector to normalize
 *
 * @return 1 if normalized, otherwise 0
 */
PLAYER_VPHYS_IMPORT(u8 CustomMath_NormalizeSubstepDirectionVec(Vec3f* targetVec))


/**
 * @brief Rotate the target point about the pivot point by a given angle along the y-axis.
 * 
 * The 'targetPoint' param will get overwritten with a new, rotated position of old 'targetPoint'
 *
 * @param targetPoint   World position to rotate and update in place
 * @param pivotPoint    World position around which the point rotates
 * @param rotAngle      Rotate targetPoint around pivotPoint by this value
 */
PLAYER_VPHYS_IMPORT(void CustomMath_RotatePointAroundY(Vec3f* targetPoint, Vec3f* pivotPoint, s16 rotAngle))


/**
 * @brief Interpolate a position while accounting for pivot movement and yaw.
 * 
 * This function uses the previous frame and the current frame to calculate the new target position in the current 
 * substep (indicated by t) without applying verlet integration. This function was designed to consider yaw rotation 
 * AND other animation-based change in position when calculating the colliders' positions in the current substep.
 * 
 * Note that this function is specifically for rotating colliders and phys limbs that are to skip verlet integration 
 * (i.e. pinned phys limbs). This function is not meant to be used for unpinned phys limbs.
 *
 * @param prevFramePos          Position in the previous frame
 * @param currFrameTargetPos    Target position in the current frame
 * @param prevFramePivotPoint   Pivot position in the previous frame
 * @param currFramePivotPoint   Pivot position in the current frame
 * @param yawRotation           Total yaw change expressed as a binary angle
 * @param t                     Interpolation fraction (current substep / # of substeps)
 * @param currSubstepNewPos     Output interpolated position
 */
PLAYER_VPHYS_IMPORT(void CustomMath_InterpolatePosWithRot(Vec3f* prevFramePos, Vec3f* currFrameTargetPos, \
    Vec3f* prevFramePivotPoint, Vec3f* currFramePivotPoint, s16 yawRotation, f32 t, Vec3f* currSubstepNewPos))


/**
 * @brief Extract and normalize directional axes using the given matrix mapped to a limb.
 *
 * Matrix local +Y becomes forward, +Z becomes left, and -X becomes down. Output vectors must refer to separate Vec3f
 * objects.
 *
 * If an axis is too short, return 0.
 *
 * @param mtx         Matrix containing the target limb's world orientation
 * @param forwardAxis Output forward direction
 * @param leftAxis    Output left direction
 * @param downAxis    Output down direction
 *
 * @return 1 if all three axes were normalized, otherwise 0
 */
PLAYER_VPHYS_IMPORT(u8 CustomMath_CaptureLimitAxes(MtxF* mtx, Vec3f* forwardAxis, Vec3f* leftAxis, Vec3f* downAxis))


/**
 * @brief Calculate directional axes for the current physics substep.
 * 
 * This function interpolates the previous frame's forward and down directions towards the current frame's target 
 * directions based on the current substep interpolation value.
 * 
 * After interpolation, the down direction is normalized. After that, the forward direction is corrected so that it is 
 * perpendicular to the down direction. Then, the forward direction is normalized also.
 * 
 * If either interpolated direction is unable to be normalized, then the function falls back to the current frame's 
 * target directions.
 *
 * The left direction is calculated using the cross product of the forward and down directions. From this, we get the 
 * forward, down, and left directions in world space for this current substep.
 *
 * Output vectors must refer to separate Vec3f objects.
 *
 * @param previousFrameForward  Previous frame's forward direction
 * @param previousFrameDown     Previous frame's down direction
 * @param targetForward         Current frame's normalized target forward direction
 * @param targetDown            Current frame's normalized target down direction, perpendicular to targetForward
 * @param t                     Interpolation fraction, normally between 0 and 1
 * @param forwardAxis           Output substep forward direction
 * @param leftAxis              Output substep left direction
 * @param downAxis              Output substep down direction
 */
PLAYER_VPHYS_IMPORT(void CustomMath_SetSubstepDirAxes(Vec3f previousFrameForward, Vec3f previousFrameDown, \
    Vec3f targetForward, Vec3f targetDown, f32 t, Vec3f* forwardAxis, Vec3f* leftAxis, Vec3f* downAxis))


/***********************************************************************

	8. Custom player actor helper functions (custom_player_actor)

***********************************************************************/

/**
 * @brief Draw a custom actor's opaque flex skeleton with the player's visual effects.
 *
 * Apply the custom actor's world position, shape rotation, and scale, then draw its skeleton using the current joint
 * table. Apply the player's hit or jinx effect to the attachment and restore the scene fog afterward when the effect 
 * is active.
 *
 * @param play       Current play state
 * @param player     Player whose visual effects the attachment should inherit
 * @param actor      Custom actor whose position, rotation, and scale place the skeleton
 * @param skelAnime  Custom actor's initialized skeleton animation and joint table
 */
PLAYER_VPHYS_IMPORT(void CustomPlayerActor_DrawFlexOpa(PlayState* play, Player* player, Actor* actor, \
    SkelAnime* skelAnime))


#undef PLAYER_VPHYS_IMPORT

#endif