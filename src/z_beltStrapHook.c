/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Applying verlet integration to each limb of Jackie's belt strap hook
    model and then drawing them to Majora's Mask recomp

========================================================================
*/

#include "z_beltStrapHook.h"
#include "proxymm_custom_actor.h"
#include "math.h"
#include "customMath.h"
#include "physics_skeleton.h"
#include "custom_player_actor.h"


/***********************************************************************

	Macros

***********************************************************************/

/*
=================
Physics-Related Macros
=================
*/
#define GRAVITY     -5.f
#define LIMB_MASS   0.3f
#define PINNED      1
#define NOT_PINNED  0
#define COLLISION_FACTOR    50

#define BELTSTRAPHOOK_NUM_BONES_WITH_NO_INWARD_ROT  0
#define BELTSTRAPHOOK_EXIT_SEARCH_STEPS 12
#define BELTSTRAPHOOK_SUBSTEPS  1           // One full frame with no substeps


/*
=================
Collider Macros
=================
*/
// Permanent Colliders
// These colliders will run for all animations of Jackie
#define BELTSTRAPHOOK_LIMB_COLLIDER_RADIUS   0.3f
#define LEFTTHIGH_COLLIDER_DEFAULT_RADIUS 4.85f
#define RIGHTTHIGH_COLLIDER_DEFAULT_RADIUS 4.85f
#define TORSO_COLLIDER_DEFAULT_RADIUS 5.5f


/*
=================
Reset Angle Macros
=================
*/
#define BELTSTRAPHOOK_RESET_ANGLE_DEFAULT       -60.f
#define BELTSTRAPHOOK_RESET_ANGLE_EPONA_RIDING  30.0f
#define BELTSTRAPHOOK_RESET_ANGLE_KAMARO        30.0f
#define BELTSTRAPHOOK_RESET_ANGLE_TRANSFORM     -60.0f


/*
=================
Rotation Angle Limit Macros
=================
*/
// Set the rotational limit of the belt strap hook chains
#define BELTSTRAPHOOK_DEFAULT_ROT_LIMIT 89.f
#define BELTSTRAPHOOK_KAMARO_UPPER_ROT_LIMIT 89.f
#define BELTSTRAPHOOK_KAMARO_LOWER_ROT_LIMIT 89.f
#define BELTSTRAPHOOK_EPONA_UPPER_ROT_LIMIT 0.f
#define BELTSTRAPHOOK_EPONA_LOWER_ROT_LIMIT 0.f


/*
=================
Skip Physics Simulation at Specified Y-Rotation
=================
*/
// Jackie's turns larger than this per frame are partly carried rigidly instead of simulated.
#define BELTSTRAPHOOK_MAX_YAW	75.f


/*
=================
Rendering Macros
=================
*/
#define MIN_CAMERA_DISTANCE 10.0f
#define FIRST_PERSON_VIEW_MODE 6
#define FLAGS ACTOR_FLAG_UPDATE_CULLING_DISABLED


/*
=================
Zero Macros
=================
*/
// These macros were set up for position-calculation operations to avoid using pure zero values
// Note: NEED TO MAKE THEM MORE DESCRIPTIVE
#define GREATER_THAN_ZERO   0.000001f
#define GREATER_THAN_ZERO2  0.00000001f
#define GREATER_THAN_ZERO3  0.0001f


/*
=================
JointTable Macros
=================
*/
// These macros are set up instead of an enum of belt strap hook limbs due to only two entries
// of jointtable being relevant, with only one of the two being actually used
#define BELTSTRAPHOOK_ROOT_POS 0    // BeltStrapHook's Root bone (position)
#define BELTSTRAPHOOK_ROOT_ROT 1    // BeltStrapHook's Root bone (rotation)


/*
=================
Externing Animations
=================
*/

// For zero-ing player velocity when Jackie is opening a door
extern void Player_Action_36(Player* player, PlayState* play);

// For keeping track of Giant's Mask transformation status
extern LinkAnimationHeader gPlayerAnim_cl_setmask;
extern LinkAnimationHeader gPlayerAnim_cl_setmaskend;
extern LinkAnimationHeader gPlayerAnim_cl_maskoff;

// For detecting when Jackie does the Kamaro dance
extern LinkAnimationHeader gPlayerAnim_alink_dance_loop;

// For detecting Jackie's specific animations while riding Epona
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_slowrun;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_fastrun;

// For crouch shielding
extern LinkAnimationHeader gPlayerAnim_link_normal_defense_free;
extern LinkAnimationHeader gPlayerAnim_link_normal_defense;
extern LinkAnimationHeader gPlayerAnim_link_bow_defense;
extern LinkAnimationHeader gPlayerAnim_link_normal_defense_wait_free;
extern LinkAnimationHeader gPlayerAnim_link_normal_defense_wait;
extern LinkAnimationHeader gPlayerAnim_link_bow_defense_wait;

// For rolling animation
extern LinkAnimationHeader gPlayerAnim_link_normal_landing_roll_free;
extern LinkAnimationHeader gPlayerAnim_link_normal_landing_roll;
extern LinkAnimationHeader gPlayerAnim_link_fighter_landing_roll_long;

// For thrust/piercing animation
// 1 handed sword
extern LinkAnimationHeader gPlayerAnim_link_fighter_pierce_kiru;
extern LinkAnimationHeader gPlayerAnim_link_fighter_pierce_kiru_end;
extern LinkAnimationHeader gPlayerAnim_link_anchor_pierce_kiru_endR;
extern LinkAnimationHeader gPlayerAnim_link_fighter_pierce_kiru_finsh;
extern LinkAnimationHeader gPlayerAnim_link_fighter_pierce_kiru_finsh_end;
extern LinkAnimationHeader gPlayerAnim_link_anchor_pierce_kiru_finsh_endR;
// 2 handed sword
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru;
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_end;
extern LinkAnimationHeader gPlayerAnim_link_anchor_Lpierce_kiru_endL;
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_finsh;
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_finsh_end;
extern LinkAnimationHeader gPlayerAnim_link_anchor_Lpierce_kiru_finsh_endR;

// Epona riding animations
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_walk_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_slowrun_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_fastrun_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_stop_muti;


/*
=================
Set up belt strap hook's joint offsets
=================
*/
// Based on the Fast64 export of gBeltStrapHook.c, indexed by belt strap hook's phys limb.
static const Vec3s beltStrapHook_defaultJointPos[BELTSTRAPHOOK_BODYPART_MAX] = {
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB1]  = { 174, -34, -364 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB2]  = { 0, 0, -230 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB3]  = { 0, 0, -191 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB4]  = { 0, 0, -234 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB5]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB6]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB7]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB8]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB9]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB10] = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_LEFTLIMB11] = { 0, 0, -252 },

    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB1]  = { -174, -34, -364 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB2]  = { 0, 0, -230 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB3]  = { 0, 0, -191 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB4]  = { 0, 0, -234 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB5]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB6]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB7]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB8]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB9]  = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB10] = { 0, 0, -254 },
    [BELTSTRAPHOOK_BODYPART_RIGHTLIMB11] = { 0, 0, -252 },
};


/*
=================
Set up Vertical Cloth Chains
=================
*/
// Define each vertical cloth chain by first phys limb (pinned), chain length (number of phys
// limbs in chain, from first pinned phys limb to last unpinned limb), and first phys bone
// (from root limb to first pinned limb of that chain)
static const PhysLimbChain belt_chains[BELTSTRAPHOOK_CHAIN_COUNT] = {
    {BELTSTRAPHOOK_BODYPART_LEFTLIMB1, 11, BELTSTRAPHOOK_BONE_ROOT_LEFT_LIMB1, -1.f, 0.f, 0},
    {BELTSTRAPHOOK_BODYPART_RIGHTLIMB1, 11, BELTSTRAPHOOK_BONE_ROOT_RIGHT_LIMB1, -1.f, 0.f, 0}
};


/*
=================
Colliders
=================
*/
// --- Torso collider ---
// Torso collider (PHYS_COLLIDER_CONSTANT)
// Settings: Default
PhysSphereSettings beltStrapHook_torsoDefault = {
    .localOffset = {0.f, 300.f, 0.f},
    .tempRadius = TORSO_COLLIDER_DEFAULT_RADIUS
};
PhysSphereCollider torsoSphereCollider = {0};   // Initialize all fields to 0


// --- Left thigh collider ---
// Left thigh collider (PHYS_COLLIDER_CONSTANT)
// Settings: Default
PhysSphereSettings beltStrapHook_leftThighDefault = {
    .localOffset = {0.f, 100.f, 0.f},
    .tempRadius = LEFTTHIGH_COLLIDER_DEFAULT_RADIUS
};
PhysSphereCollider leftThighSphereCollider = {0};


// --- Right thigh collider ---
// Right thigh collider (PHYS_COLLIDER_CONSTANT)
// Settings: Default
PhysSphereSettings beltStrapHook_rightThighDefault = {
    .localOffset = {0.f, 100.f, 0.f},
    .tempRadius = RIGHTTHIGH_COLLIDER_DEFAULT_RADIUS
};
PhysSphereCollider rightThighSphereCollider = {0};


// Keep track of all the colliders in a table
PhysSphereColliderEntry beltStrapHook_colliderEntries[] = {
    // Torso collider
    {
        .collider = &torsoSphereCollider,
        .limbIndex = PLAYER_LIMB_TORSO,
        .behavior = PHYS_COLLIDER_CONSTANT,
        .defaultSettings = &beltStrapHook_torsoDefault,
        .altSettingsAndConditions = NULL,
        .altSettingsAndConditionsCount = 0
    },
    // Left thigh back collider
    {
        .collider = &leftThighSphereCollider,
        .limbIndex = PLAYER_LIMB_LEFT_THIGH,
        .behavior = PHYS_COLLIDER_CONSTANT,
        .defaultSettings = &beltStrapHook_leftThighDefault,
        .altSettingsAndConditions = NULL,
        .altSettingsAndConditionsCount = 0
    },
    // Right thigh back collider
    {
        .collider = &rightThighSphereCollider,
        .limbIndex = PLAYER_LIMB_RIGHT_THIGH,
        .behavior = PHYS_COLLIDER_CONSTANT,
        .defaultSettings = &beltStrapHook_rightThighDefault,
        .altSettingsAndConditions = NULL,
        .altSettingsAndConditionsCount = 0
    }
};

// Number of collider entries for belt strap hook
int beltStrapHook_colliderEntryCount = sizeof(beltStrapHook_colliderEntries) /
    sizeof(beltStrapHook_colliderEntries[0]);


// Every capsule connection (constant and situational) that may be used.
// Connections are active only when both endpoint spheres are enabled.
static PhysSphereCollider* beltStrapHook_potentialCapsulePairs[][2] = {
    { &torsoSphereCollider, &torsoSphereCollider },
    { &leftThighSphereCollider, &rightThighSphereCollider }
};


/*
=================
Rotation Limits and Reset Settings
=================
*/

static const PhysChainRotationPreset beltStrapHook_defaultRotation = {
    .resetAngle = BELTSTRAPHOOK_RESET_ANGLE_DEFAULT,
    .upperChainLimAngle = BELTSTRAPHOOK_DEFAULT_ROT_LIMIT,
    .lowerChainLimAngle = BELTSTRAPHOOK_DEFAULT_ROT_LIMIT
};

static const PhysChainRotationPreset beltStrapHook_kamaroRotation = {
    .resetAngle = BELTSTRAPHOOK_RESET_ANGLE_KAMARO,
    .upperChainLimAngle = BELTSTRAPHOOK_KAMARO_UPPER_ROT_LIMIT,
    .lowerChainLimAngle = BELTSTRAPHOOK_KAMARO_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset beltStrapHook_fastRideRotation = {
    .resetAngle = BELTSTRAPHOOK_RESET_ANGLE_EPONA_RIDING,
    .upperChainLimAngle = BELTSTRAPHOOK_EPONA_UPPER_ROT_LIMIT,
    .lowerChainLimAngle = BELTSTRAPHOOK_EPONA_LOWER_ROT_LIMIT
};

static u8 BeltStrapHook_IsFastRiding(Player* player) {
    return player->skelAnime.animation == &gPlayerAnim_link_uma_anim_fastrun;
}

static const PhysChainRotationPresetEntry beltStrapHook_rotationEntries[] = {
    { BeltStrapHook_IsKamaroDancing, &beltStrapHook_kamaroRotation },
    { BeltStrapHook_IsFastRiding,    &beltStrapHook_fastRideRotation }
};


/*
=================
Set up Physics Object Def for Belt Strap Hook
=================
*/
// This is used as a default phys chain setting for the belt strap hook physics object.
static const PhysObjectDef beltStrapHook_physDef = {
    .chains = belt_chains,
    .chainCount = BELTSTRAPHOOK_CHAIN_COUNT,
    .defaultJointPos = beltStrapHook_defaultJointPos,
    .limbCount = BELTSTRAPHOOK_BODYPART_MAX,
    .rootLimb = BELTSTRAPHOOK_BODYPART_ROOT,
    .boneCount = BELTSTRAPHOOK_BONE_MAX,
    .rootPosIndex = BELTSTRAPHOOK_ROOT_POS,
    .rootRotIndex = BELTSTRAPHOOK_ROOT_ROT,
    .baseMass = LIMB_MASS,
    .collisionRadius = BELTSTRAPHOOK_LIMB_COLLIDER_RADIUS,
    .substeps = BELTSTRAPHOOK_SUBSTEPS,
	.iterBudget = COLLISION_FACTOR,
	.exitSearchSteps = BELTSTRAPHOOK_EXIT_SEARCH_STEPS,
	.maxYawDegrees = BELTSTRAPHOOK_MAX_YAW,
    .playerAttachmentLimb = PLAYER_LIMB_TORSO,
    .rootXOffset = -16384,
    .negateRootZ = 1,
    .firstBoneRotation = PHYS_FIRST_BONE_ROTATE_XY,
    .gravity = GRAVITY,
    .solveOnResetFrame = 0,
    .defaultRotation = &beltStrapHook_defaultRotation,
    .rotationEntries = beltStrapHook_rotationEntries,
    .rotationEntryCount = sizeof(beltStrapHook_rotationEntries) /
                          sizeof(beltStrapHook_rotationEntries[0]),
};


RECOMP_IMPORT("*", int recomp_printf(const char* fmt, ...));
RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char* key));


/***********************************************************************

	Belt Strap Hook Physics

***********************************************************************/

/*
=================
Set Belt Strap Hook as Custom Actor
=================
*/
// Sets profile for belt strap hook before registering it as actor
ActorProfile BeltStrapHook_Profile = {
    ACTOR_ID_MAX,
    ACTORCAT_ITEMACTION,
    FLAGS,
    GAMEPLAY_KEEP,
    sizeof(BeltStrapHook),
    BeltStrapHook_Init,
    BeltStrapHook_Destroy,
    BeltStrapHook_Update,
    BeltStrapHook_Draw,
};

s16 CUSTOM_ACTOR_BELTSTRAPHOOK = ACTOR_ID_MAX;


/**
 * @brief Register belt strap hook as custom actor
 */
RECOMP_CALLBACK("*", recomp_on_init) void BeltStrapHook_OnRecompInit() {
    CUSTOM_ACTOR_BELTSTRAPHOOK = CustomActor_Register(&BeltStrapHook_Profile);
}


/*
=================
Belt Strap Hook Init
=================
*/
BeltStrapHook* gPlayerBeltStrapHook = NULL;
PlayState* gPlayStateBeltStrapHook = NULL;


/**
 * @brief Create custom actor for belt strap hook on player_init
 * 
 * @param thisx     Actor pointer
 * @param play      Current playstate
 */
RECOMP_HOOK("Player_Init") void BeltStrapHook_on_player_init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_outfit") && gPlayerBeltStrapHook == NULL) {
        Actor_SpawnAsChildAndCutscene(&play->actorCtx, play, CUSTOM_ACTOR_BELTSTRAPHOOK, 
                                    -367.0f, 0.0f, -245.0f, 0, 0x8000, 0, 0, 0, 0, 0);
    }
}


/**
 * @brief Check whether Jackie is performing the Kamaro dance.
 * 
 * The function is primarily used to change a torso collider's size during the duration of the Kamaro
 * dance. This function is also used to change the reset and rotation limit of the belt strap hook 
 * chains during the duration of the Kamaro dance.
 * 
 * @param player    Player instance
 */
u8 BeltStrapHook_IsKamaroDancing(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_alink_dance_loop);
}


/**
 * @brief Check whether Jackie is in first person view.
 * 
 * There are several different types of first person views.
 * 
 *  - PLAYER_STATE1_100000 indicates first person mode for bow/hookshot
 * 
 *  - Camera->mode helps indicate first person mode for C-Up
 * 
 *  - There is no player state for the transition into regular C-Up first person, so distance between 
 *    camera and head is also used
 * 
 * This function is primarily used to indicate if the belt strap hook chains need to be reset.
 * 
 * @param play      Current playstate
 * @param player    Player instance
 */
u8 BeltStrapHook_IsInFirstPerson(PlayState* play, Player* player) {
    // Only consider case when Jackie is in human form.
    if (player->transformation != PLAYER_FORM_HUMAN) {
        return 0;
    }

    // Get camera's distance from Jackie's head's position.
    Camera* camera = GET_ACTIVE_CAM(play);
    f32 cameraDist = Math_Vec3f_DistXYZ(&play->view.eye, &player->bodyPartsPos[PLAYER_BODYPART_HEAD]);

    // If the camera is beyond the preset max distance between the camera and Jackie's head, then
    // consider the current state to not be in first person view.
    // This is done because Camera->mode becomes FIRST_PERSON_VIEW_MODE the moment C-Up is pressed,
    // even before the camera actually reaches Jackie's head during the camera transition phase.
    if (cameraDist >= MIN_CAMERA_DISTANCE) {
        return 0;
    }

    // At this point, the camera is very close to Jackie's head.
    // C-Up first person
    if (camera->mode == FIRST_PERSON_VIEW_MODE) {
        return 1;
    }

    // Bow or hookshot first person
    if (player->stateFlags1 & PLAYER_STATE1_100000) {
        return 1;
    }

    return 0;
}


/**
 * @brief Initialize belt strap hook model and actor along with its limbs
 *
 * This function initializes the belt strap hook model and its custom actor. When doing this, the function also
 * takes the standardLimbs' positions of the beltStrapHook model (gBeltStrapHookSkel.c/h) generated via Fast 64. 
 * These positions are then stored into the phys limbs, which are used for verlet integration.
 * 
 * @param thisx		Actor
 * @param play		Current playstate
 */
void BeltStrapHook_Init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_outfit")) {
		// Initialize belt strap hook's states
        Player* player = GET_PLAYER(play);
        BeltStrapHook* this = (BeltStrapHook*)thisx;
        this->actor.room = -1;
        this->wasTransformingIntoGiant = 0;
        this->wasGiant = 0;
        this->wasKamaroDancing = 0;

        // Initialize the physics object state for belt strap hook.
        // Connect this belt strap hook's working data to its model definition.
        // The remaining members start at zero, including both readiness flags.
        this->physics = (PhysObject){
            .def = &beltStrapHook_physDef,
            .needsReset = 1,
            .physLimbs = this->physLimbs,
            .physBones = this->physBones,
            .bodyPartsPos = this->bodyPartsPos,
			.simHistory.ready = 0,
            .attachment.axesReady = 0,
			.prevPins = this->prevPins,
			.targetPins = this->targetPins,
			.targetLengths = this->targetLengths,
			.outwardDirs = this->outwardDirs,
			.outwardReady = this->outwardReady,
			.preparedCapsules = this->preparedCapsules,
            .colliderEntries = beltStrapHook_colliderEntries,
            .colliderEntryCount = beltStrapHook_colliderEntryCount,
            .potentialPairs = beltStrapHook_potentialCapsulePairs,
            .potentialPairCount = sizeof(beltStrapHook_potentialCapsulePairs) /
                sizeof(beltStrapHook_potentialCapsulePairs[0]),
        };

        // Connect each physics index to the limb or bone stored on this belt strap hook.
        PhysObject_BindLimbsAndBones(&this->physics, this->limbs, this->bones);

        // Initialize with default reset and rotation angle limits.
        PhysObject_UpdateRotationSettings(&this->physics, player, player->transformation == PLAYER_FORM_HUMAN, 
            NULL);

        // Initialize settings for every sphere collider entry.
        PhysCol_InitSphereColliderEntries(beltStrapHook_colliderEntries, beltStrapHook_colliderEntryCount);

        // Initialize pointer to belt strap hook actor and playstate.
        gPlayerBeltStrapHook = this;
        gPlayStateBeltStrapHook = play;

        Actor_SetScale(&this->actor, 0.01f);
        SkelAnime_InitFlex(
            play,
            &this->skelAnime,
            &gBeltStrapHookSkel,
            NULL,
            this->jointTable,
            this->morphTable,
            GBELTSTRAPHOOKSKEL_NUM_LIMBS
        );

        // Verlet Integration starts here
        Verlet_InitPhysPlayer(&gBeltStrapHookPhysPlayer, player);
        PhysObject_Init(&this->physics, &this->actor, &player->actor, this->skelAnime.jointTable, 
            player->bodyPartsPos[PLAYER_BODYPART_HEAD], gBeltStrapHookPhysPlayer.curr_vel);
    }
}


/**
 * @brief Reset the belt strap hook's phys limbs' position when Jackie's door opening animation plays.
 */
RECOMP_HOOK("Player_Door_Knob") void BeltStrapHook_ResetOnDoorOpen(PlayState* play, Player* player,
    Actor* door) {
    // Ignore this if Jackie is not in human form and belt strap hook is not drawn.
    if (player != GET_PLAYER(play) || player->transformation != PLAYER_FORM_HUMAN ||
        gPlayerBeltStrapHook == NULL) {
        return;
    }

    // If Jackie is human and belt strap hook is being drawn, then make sure to reset belt strap hook shape.
    gPlayerBeltStrapHook->physics.needsReset = 1;
}


/*
=================
Belt Strap Hook Destroy
=================
*/
/**
 * @brief Destroy belt strap hook model and actor
 * 
 * @param thisx		Actor pointer
 * @param play		Current playstate
 */
void BeltStrapHook_Destroy(Actor* thisx, PlayState* play) {
    gPlayerBeltStrapHook = NULL;
}


/*
=================
Belt Strap Hook Update
=================
*/

/**
 * @brief Select collider settings before Jackie is drawn.
 */
RECOMP_HOOK("Player_Draw") void BeltStrapHook_on_Player_Draw(Actor* thisx, PlayState* play) {
    // Get player
    Player* player = GET_PLAYER(play);

    // If player is null, belt strap hook actor is null, or outfit is not set to "cadet jackie", then get out.
    if (thisx != &player->actor || gPlayerBeltStrapHook == NULL || !recomp_get_config_u32("change_outfit")) {
        return;
    }

    // Select collider settings before Jackie is drawn.
    PhysCol_ApplySphereColliderEntries(beltStrapHook_colliderEntries, beltStrapHook_colliderEntryCount, player);
}


/**
 * @brief Get Jackie's torso limb's world position and rotation and also set up collider center world 
 * positions.
 */
RECOMP_HOOK("Player_PostLimbDrawGameplay") void BeltStrapHook_on_Player_PostLimbDrawGameplay( PlayState* play, 
    s32 limbIndex, Gfx** dList1, Gfx** dList2, Vec3s* rot, Actor* actor) {
    // Get player.
    Player* player = GET_PLAYER(play);

    // If player is null, belt strap hook is null, or outfit is not set to "Cadet Jackie", then get out.
    if (actor != &player->actor || gPlayerBeltStrapHook == NULL || !recomp_get_config_u32("change_outfit")) {
        return;
    }

    // Attach the belt strap hook to the limb specified in physdef (torso limb here) and perform its physics
    PhysObject_OnPlayerLimbDraw(&gPlayerBeltStrapHook->physics, limbIndex);
}


/**
 * @brief Update draw state of belt strap hook based on current state of player
 * 
 * This function updates the draw state of the belt strap hook based on the player's current state. In other 
 * words, it assigns a variable (hideInFirstPerson) indicating whether the belt strap hook should be drawn or 
 * not based on the following states:
 * 
 * 1. C-Up First Person View:
 * 
 *      - If the camera is in first person mode AND is less than a specific distance away from the player's 
 *        head, then hide the belt strap hook
 * 
 * 2. Bow/Hookshot First Person View
 * 
 *      - If the player is in first person view with bow or hookshot And the camera is less than a specific
 *        distance away from the player's head, then hide the belt strap hook
 * 
 * 3. Transformed into non-human
 *      - If the player transforms into a non-human form (Deku, Goron, Zora, FD), then hide the belt strap hook
 * 
 * @param thisx Belt strap hook actor
 * @param play  Current playstate
 */
void BeltStrapHook_Update(Actor* thisx, PlayState* play) {
    Player* player = GET_PLAYER(play);
    BeltStrapHook* this = (BeltStrapHook*)thisx;

    PhysObject_UpdateRotationSettings(&this->physics, player, player->transformation == PLAYER_FORM_HUMAN, 
            NULL);

    /********************************
     Kamaro Dance Reset
    ********************************/

    // Restore the ordinary reset shape when the dance ends.
    if (this->wasKamaroDancing && !BeltStrapHook_IsKamaroDancing(player)) {
        this->physics.needsReset = 1;
    }

    this->wasKamaroDancing = BeltStrapHook_IsKamaroDancing(player);

    /********************************
     Giant's Mask Transformation Reset
    ********************************/
    // Transforming into Giant
    // Track the Giant's mask tranformation animation phase
    // gPlayerAnim_cl_setmask and gPlayerAnim_cl_setmaskend indicate Jackie is transforming
    // while beginning to wear the Giant's mask
    // Credit: Neirn
    u8 playingMaskAnimation = (player->skelAnime.animation == &gPlayerAnim_cl_setmask ||
        player->skelAnime.animation == &gPlayerAnim_cl_setmaskend);

    // Reset when the mask animation sequence ends with the Giant's Mask equipped.

    // Keep track of the Giant's mask transformation animation phase ending when:
    // - Jackie was in the transformation animation phase in the previous frame
    // - Jackie is not in the transformation animation phase in the current frame
    // - Jackie is currently wearing the Giant's mask
    if (this->wasTransformingIntoGiant && !playingMaskAnimation && 
        player->currentMask == PLAYER_MASK_GIANT) {
        this->physics.needsReset = 1;
    }

    // Keep track of the current frame's state with the transformation animation phase for next frame
    this->wasTransformingIntoGiant = playingMaskAnimation;

    // Transforming from Giant to Normal (Removing Giant's Mask)
    // Keep note of Jackie's current scale (If she's a Giant, it should be greater than 0.01f)
    f32 giantScale = player->actor.scale.x;

    // If Jackie's actor scale is greater than her normal scale (0.01f), then remember for next frame that
    // she's a Giant in the current frame.
    if (giantScale > 0.01f) {
        this->wasGiant = 1;
    }

    // If Jackie was a giant in the previous frame but her scale in the current frame is normal size (0.01f),
    // then she's no longer a Giant in the current frame.
    if (this->wasGiant && giantScale == 0.01f) {
        this->wasGiant = 0;

        // Make another check on if she's human form and she's not wearing any mask right now.
        if (player->transformation == PLAYER_FORM_HUMAN && player->currentMask == PLAYER_MASK_NONE) {
            this->physics.needsReset = 1;
        }
    }

    /********************************
     Transformation from Non-Human to Human
    ********************************/
    // Get reset positions of belt strap hook's phys limbs when transforming from non-human to human
    if (player->transformation != PLAYER_FORM_HUMAN) {
        this->physics.needsReset = 1;
    }

    /********************************
     First-Person Camera
    ********************************/
    // Keep a reset pending while Jackie is in first person.
    if (BeltStrapHook_IsInFirstPerson(play, player)) {
        this->physics.needsReset = 1;
    }

    /********************************
     Transformation into Non-Human
    ********************************/
    // Remove belt strap hook when player transforms from human to non-human
    if (player->transformation != PLAYER_FORM_HUMAN && gPlayerBeltStrapHook != NULL &&
        player->actor.draw == NULL) {
        Actor_Kill(&this->actor);
        gPlayerBeltStrapHook = NULL;
        return;
    }
}


/*
=================
Belt Strap Hook Draw
=================
*/

/**
 * @brief Update the belt strap hook physics and draw its skeleton after the player finishes drawing.
 *
 * The player's limb draw hooks capture the torso pose and collider positions used by the belt strap hook. This 
 * hook runs when Player_Draw returns, so the physics update can use the attachment and collider data from the 
 * current draw.
 *
 * On an eligible, unpaused draw, calculate the net force from Jackie's movement and gravity.
 * PhysObject_UpdateBodyPartsPos then handles any requested reset, positions the root and pinned limbs from the 
 * torso pose, prepares the active colliders, and solves the belt strap hook chains. If the chains were rebuilt 
 * and solved, clear the pending animation-end reset preset. A skipped update leaves the preset available for the next 
 * rebuild attempt.
 *
 * Once the simulation history is ready, rotate the belt strap hook's skeleton joints from the simulated bone 
 * positions and draw the model. While paused, draw the last pose without advancing the simulation. First-person 
 * bow or hookshot use hides the belt strap hook and requests a reset for the next eligible physics update.
 */
RECOMP_HOOK_RETURN ("Player_Draw") void main_Draw_BeltStrapHook_with_Physics(void) {
    // Only draw when mod's config indicates that cadet outfit model needs to be drawn instead of 'default'
    if (!recomp_get_config_u32("change_outfit") || gPlayerBeltStrapHook == NULL || 
    gPlayStateBeltStrapHook == NULL) {
        return;
    }
    
    // Call player and belt strap hook's current state
    Player* player = GET_PLAYER(gPlayStateBeltStrapHook);
    PlayState* play = gPlayStateBeltStrapHook;

    // Only draw when human and not transforming into non-human form
    if (recomp_get_config_u32("change_outfit") && gPlayerBeltStrapHook != NULL && 
        player->transformation == PLAYER_FORM_HUMAN && player->actor.draw != NULL && 
        !(player->stateFlags2 & PLAYER_STATE2_20000000)) {
        BeltStrapHook* this = gPlayerBeltStrapHook;

        // Don't draw belt strap hooks while in first person view with bow or hookshot
        if (BeltStrapHook_IsInFirstPerson(play, player)) {
            this->physics.needsReset = 1;
            return;
        }

        // Update belt strap hook physics only when game is not paused or in transition state into pause menu
        if (play->pauseCtx.state == 0) {
            // Prepare colliders for this frame.
            PhysSphereCollider* activePairs[BELTSTRAPHOOK_CAPSULE_CAPACITY][2];

            // Update the physics limbs and rotate the actual belt strap hook actor's skeleton joints based on 
            // physics.
            PhysObjectFrameResult frameResult = PhysObject_UpdatePose(&this->physics, &this->actor, player, 
                &gBeltStrapHookPhysPlayer, this->skelAnime.jointTable, activePairs);

            if (frameResult == PHYS_OBJECT_FRAME_SKIPPED) {
                return;
            }
        }

        // Draw belt strap hook with all the physics-based rotations and with visual game states (e.g. blinking 
        // effect).
        CustomPlayerActor_DrawFlexOpa(play, player, &this->actor, &this->skelAnime);
    }
}


/**
 * @brief Function unused; use main_Draw_BeltStrapHook_with_Physics() instead.
 * 
 * All drawing functionality has been moved to main_Draw_BeltStrapHook_with_Physics() due to this function not 
 * firing during the Song of Time, Inverted Song of Time, Double Song of Time cutscenes.
 * 
 * In other words, the belt strap hooks model does not get drawn for the frame during these cutscenes, removing 
 * them from the game during the cutscene.
 */
void BeltStrapHook_Draw(Actor* thisx, PlayState* play) {

}