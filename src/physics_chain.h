/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics chain and limb system to be used alongside verlet physics designed for Majora's Mask Recomp

========================================================================
*/

#ifndef Z_PHYS_CHAIN_H
#define Z_PHYS_CHAIN_H

#include "math.h"
#include "ultra64.h"
#include "global.h"
#include "verlet_physics.h"


/***********************************************************************

	Physics Chain and Limb System

***********************************************************************/
// Chain of phys limbs
typedef struct {
    s16 startLimb;              // Index of chain’s first pinned limb, excluding the shared root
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
    s16 rootLimb;           // The first pinned limb of all phys chains associated with same phys object attaches to the same phys limb (root limb).
    Vec3s worldRotation;    // Current rotation of physics object relative to the world (global)
    Vec3f pinnedVelocity;   // Initial velocity assigned to phys chain's pinned phys limb
    f32 scale;              // Multiplier applied to rotated default offsets
    f32 baseMass;           // Starting value used to calculate each limb’s mass, where baseMass * (row + 1)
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


void PhysChain_UpdateRotationSettings(PhysChainActorRotationSettings* actorSettings, 
    const PhysChainRotationPreset* chainRotPreset);
const PhysChainRotationPreset* PhysChain_SelectRotationPreset(Player* player,
    const PhysChainRotationPreset* defaultPreset, const PhysChainRotationPresetEntry entries[], int entryCount);
u8 PhysChain_GetOutwardDirection(const PhysLimbChain* physChain, Vec3f forwardAxis, Vec3f leftAxis, Vec3f* outwardDir);
void PhysChain_InitChain(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[], 
    const PhysLimbChain* physChain, const PhysChainInitSettings* physChainSettings);
void PhysChain_InitChains(PhysLimb* gPhysLimbs[], PhysBone* gPhysBones[], Vec3f bodyPartsPos[], Vec3f rootWorldPos, 
    const PhysLimbChain physChains[], int chainCount, const PhysChainInitSettings* settings);
u8 PhysChain_ResetChain(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], const PhysLimbChain* physChain,
    const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, f32 scale);
u8 PhysChain_ResetChains(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], const PhysLimbChain physChains[], 
    int chainCount, const PhysDirectionFrame* physDirectionFrame, f32 resetAngle, f32 scale);
void PhysChain_UpdatePinnedLimb(PhysLimb* physLimb, Vec3f rootWorldPos, Vec3s rootJointRotation,
    Vec3s worldRotation, f32 scale, Vec3f* bodyPartPos);
void PhysChain_UpdatePinnedLimbs(PhysLimb* gPhysLimbs[], Vec3f bodyPartsPos[], const PhysLimbChain physChains[], 
    int chainCount, Vec3f rootWorldPos, Vec3s rootJointRotation, Vec3s playerRotation, f32 scale);
void PhysChain_ApplyBoneRotationLimit(PhysLimb* parentPhysLimb, PhysLimb* childPhysLimb, Vec3f outwardDir,
    Vec3f downAxis, u8 limitInward, s16 maxUpwardRotLim);
void PhysChain_ApplyChainRotationLimits(PhysLimb* gPhysLimbs[], const PhysLimbChain* physChain, 
    Vec3f outwardDir, Vec3f downAxis, const PhysChainRotationSettings* rotLimits);

#endif