/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics skeleton rotation system to be used alongside verlet physics and phys chains designed for 
    Majora's Mask Recomp

========================================================================
*/

#ifndef Z_PHYS_SKELETON_H
#define Z_PHYS_SKELETON_H

#include "physics_chain.h"

/***********************************************************************

	Physics Skeleton Manipulation System

***********************************************************************/

// Determine how to rotate the phys bone at the chain's first pinned phys limb.
// This joint controls the phys bone connecting the pinned limb to the first unpinned limb.
typedef enum {
    PHYS_FIRST_BONE_ROTATE_XY,          // Find bone's's X and Y rotation at pinned limb to unpinned limb. Set its Z rotation to 0.
                                        // Example: Belt strap hook
    PHYS_FIRST_BONE_ROTATE_FROM_PINNED  // Use existing RotateFromPinned calculation to rotate phys bone from its default direction 
                                        // toward the first unpinned limb's calculated next position
                                        // Example: Ponytail & Overcoat
} PhysFirstBoneRotation;


void PhysSkel_InitRootPose(Actor* physActor, const Actor* playerActor, Vec3f initialWorldPos,
    Vec3s jointTable[], s16 rootPosIndex, s16 rootRotIndex);
void PhysSkel_RotateJoints(Vec3s actorShapeRot, Vec3s jointTable[], s16 rootRotIndex, PhysBone* physBones[], 
    const PhysLimbChain physChains[], int chainCount, PhysFirstBoneRotation firstBoneRotation);


#endif