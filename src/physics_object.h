/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics object system to represent Fast64 player model actors with real time physics

========================================================================
*/

#ifndef Z_PHYS_OBJECT_H
#define Z_PHYS_OBJECT_H

#include "physics_simulation.h"
#include "physics_skeleton.h"


/***********************************************************************

	Physics Object System

***********************************************************************/
// Reset status for phys chains of physics object
typedef enum {
    PHYS_RESET_NONE = 0,    // No reset requested
    PHYS_RESET_SOFT = 1,    // Normal reset (colliders & sideways limits still run)
    PHYS_RESET_HARD = 2     // Hard reset (ignores colliders & sideways limits on the reset frame)
} PhysResetMode;

// Status that indicates if the physics chains of the physics object was successfull rebuilt.
// In this version, this is just used to let the codebase know when to change the reset and
// rotation angle limit for a physics object's phys chains.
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


u8 PhysObject_TryResetShape(PhysObject* physObj, f32 scale);
void PhysObject_BindLimbsAndBones(PhysObject* physObj, PhysLimb limbs[], PhysBone bones[]);
void PhysObject_Init(PhysObject* physObj, Actor* physActor, const Actor* playerActor, Vec3s jointTable[], 
    Vec3f initialWorldPos, Vec3f pinnedVelocity);
PhysObjectFrameResult PhysObject_SolveFrame(PhysObject* physObj, const Actor* physActor, Vec3f force, 
	Vec3f velocity, PhysSphereCollider* capsulePairs[][2], int capsuleCount);
PhysObjectFrameResult PhysObject_UpdateBodyPartsPos(PhysObject* physObj, Actor* physActor, Player* player, 
    PhysPlayer* physPlayer, Vec3s jointTable[], s32 rootXOffset, u8 negateRootZ, Vec3f force,
    PhysSphereCollider* activePairs[][2]);
void PhysObject_PreparePinnedPose(PhysObject* physObj, Actor* physActor, const Actor* playerActor, 
    Vec3s jointTable[], Vec3s rootJointRot);
void PhysObject_CaptureAttachment(PhysObject* physObj, MtxF* limbMtx);
void PhysObject_UpdateRotationSettings(PhysObject* physObj, Player* player, u8 allowAlternatives, 
    const PhysChainRotationPreset* pendingPreset);
void PhysObject_OnPlayerLimbDraw(PhysObject* physObj, s32 limbIndex);
PhysObjectFrameResult PhysObject_UpdatePose(PhysObject* physObj, Actor* physActor, Player* player, 
    PhysPlayer* physPlayer, Vec3s jointTable[], PhysSphereCollider* activePairs[][2]);
s16 PhysObject_PrepareColliders(PhysObject* physObj, f32 colliderScale,
    PhysSphereCollider* activePairs[][2]);

#endif