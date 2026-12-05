/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics simulation system using verlet integration and Majora's Mask's skeleton

========================================================================
*/

#ifndef PHYS_SIM_H
#define PHYS_SIM_H

#include "physics_chain.h"
#include "physics_collision.h"


/***********************************************************************

	Physics System using Verlet Integration and MM Skeleton

***********************************************************************/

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


void PhysSim_SolveFrame(PhysSimFrame* physSimFrame, PhysSimHistory* physSimHistory);

#endif