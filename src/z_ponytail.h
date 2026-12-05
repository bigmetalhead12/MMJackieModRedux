/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

========================================================================
*/

#ifndef Z_PONYTAIL_H
#define Z_PONYTAIL_H

#include "ultra64.h"
#include "global.h"
#include "gPonytailSkel.h"
#include "verlet_physics.h"
#include "physics_collision.h"
#include "physics_chain.h"
#include "physics_simulation.h"
#include "physics_object.h"


/***********************************************************************

	Macros

***********************************************************************/

/*
=================
Ponytail Physics Object Macros
=================
*/

#define PONYTAIL_CHAIN_COUNT 1			// Number of phys chain(s) associated with ponytail actor
#define PONYTAIL_CAPSULE_CAPACITY 1     // Max # of capsule colliders


/***********************************************************************

	Ponytail Physics

***********************************************************************/
// Set up physics object that carries velocity and rotation of ponytail actor
PhysPlayer gJackiePhysPlayer;

// StandardLimb of ponytail's model generated through Fast 64
extern StandardLimb gPonytailSkelLimb_000;
extern StandardLimb gPonytailSkelLimb_001;
extern StandardLimb gPonytailSkelLimb_002;
extern StandardLimb gPonytailSkelLimb_003;
extern StandardLimb gPonytailSkelLimb_004;
extern StandardLimb gPonytailSkelLimb_005;

// Enum for indicating ponytail's skeleton limbs
typedef enum PonytailBodyPart {
    /* 0x00 */ PONYTAIL_BODYPART_ROOT,      // Root
    /* 0x01 */ PONYTAIL_BODYPART_LIMB1,     // Limb1
    /* 0x02 */ PONYTAIL_BODYPART_LIMB2,     // Limb2
    /* 0x03 */ PONYTAIL_BODYPART_LIMB3,     // Limb3
    /* 0x04 */ PONYTAIL_BODYPART_LIMB4,     // Limb4
    /* 0x05 */ PONYTAIL_BODYPART_LIMB5,     // Limb5 (last limb)
    /* 0x06 */ PONYTAIL_BODYPART_MAX
} PonytailBodyPart;

// Enum for indicating ponytail's bones (where each bone contains 2 limbs)
typedef enum PonytailBoneIndex {
    /* 0x00 */ PONYTAIL_BONE_ROOT_LIMB1,    // Root & Limb1
    /* 0x01 */ PONYTAIL_BONE_LIMB1_LIMB2,   // Limb1 & Limb2
    /* 0x02 */ PONYTAIL_BONE_LIMB2_LIMB3,   // Limb2 & Limb3
    /* 0x03 */ PONYTAIL_BONE_LIMB3_LIMB4,   // Limb3 & LimB4
    /* 0x04 */ PONYTAIL_BONE_LIMB4_LIMB5,   // Limb4 & LimB5
    /* 0x05 */ PONYTAIL_BONE_MAX            // Limb5
} PonytailBoneIndex;

// Ponytail struct 
struct Ponytail;

typedef void (*PonytailActionFunc)(struct Ponytail*, struct PlayState*);

typedef struct Ponytail {
    Actor actor;
    SkelAnime skelAnime;
    Vec3s jointTable[GPONYTAILSKEL_NUM_LIMBS];
    Vec3s morphTable[GPONYTAILSKEL_NUM_LIMBS];
    Vec3f bodyPartsPos[PONYTAIL_BODYPART_MAX];
    PhysObject physics;
    u8 wasTransformingIntoGiant;
    u8 wasGiant;
    u8 wasKamaroDancing;
    /* Backing arrays for physics struct object */
	Vec3f prevPins[PONYTAIL_BODYPART_MAX];
	Vec3f targetPins[PONYTAIL_BODYPART_MAX];
	f32 targetLengths[PONYTAIL_BONE_MAX];
	Vec3f outwardDirs[PONYTAIL_CHAIN_COUNT];
	u8 outwardReady[PONYTAIL_CHAIN_COUNT];
	PhysCapsuleCollider preparedCapsules[PONYTAIL_CAPSULE_CAPACITY];
    /* Phys limbs and bones belonging to this ponytail instance */
    PhysLimb limbs[PONYTAIL_BODYPART_MAX];
    PhysBone bones[PONYTAIL_BONE_MAX];
    /* Pointers used by the existing physics functions */
    PhysLimb* physLimbs[PONYTAIL_BODYPART_MAX];
    PhysBone* physBones[PONYTAIL_BONE_MAX];
} Ponytail;


void Ponytail_Init(Actor* thisx, PlayState* play);
void Ponytail_Destroy(Actor* thisx, PlayState* play);
void Ponytail_Update(Actor* thisx, PlayState* play);
void Ponytail_Draw(Actor* thisx, PlayState* play);

u8 Ponytail_IsInFirstPerson(PlayState* play, Player* player);

#endif