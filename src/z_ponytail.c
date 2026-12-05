/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Applying verlet integration to each limb of Jackie's ponytail model
    and then drawing them to Majora's Mask recomp

========================================================================
*/

#include "z_ponytail.h"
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
#define LIMB_MASS   1.f
#define PINNED      1
#define NOT_PINNED  0
#define COLLISION_FACTOR    30

#define PONYTAIL_NUM_BONES_WITH_NO_INWARD_ROT  0
#define PONYTAIL_EXIT_SEARCH_STEPS 12
#define PONYTAIL_SUBSTEPS  1            // One full frame with no substeps


/*
=================
Collider Macros
=================
*/
// Permanent Colliders
// These colliders will run for all animations of Jackie
#define PONYTAIL_LIMB_COLLIDER_RADIUS  0.3f
#define NECK_COLLIDER_RADIUS 2.f


/*
=================
Reset Angle Macros
=================
*/
#define PONYTAIL_RESET_ANGLE_DEFAULT       -90.f
#define PONYTAIL_RESET_ANGLE_TRANSFORM     -90.0f


/*
=================
Rotation Angle Limit Macros
=================
*/
// Set the rotational limit of the ponytail chains
#define PONYTAIL_DEFAULT_ROT_LIMIT 89.f


/*
=================
Skip Physics Simulation at Specified Y-Rotation
=================
*/
// Jackie's turns larger than this per frame are partly carried rigidly instead of simulated.
#define PONYTAIL_MAX_YAW    75.f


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
// These macros are set up instead of an enum of ponytail limbs due to only two entries
// of jointtable being relevant, with only one of the two being actually used
#define PONYTAIL_ROOT_POS 0     // Ponytail's Root bone (position)
#define PONYTAIL_ROOT_ROT 1     // Ponytail's Root bone (rotation)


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


/*
=================
Set up belt strap hook's joint offsets
=================
*/
// Based on the Fast64 export of gPonytail.c, indexed by ponytail's phys limb.
static const Vec3s ponytail_defaultJointPos[PONYTAIL_BODYPART_MAX] = {
    [PONYTAIL_BODYPART_LIMB1] = { 0, 157, -340 },
    [PONYTAIL_BODYPART_LIMB2] = { 0, 0, -206 },
    [PONYTAIL_BODYPART_LIMB3] = { 0, 0, -191 },
    [PONYTAIL_BODYPART_LIMB4] = { 0, 0, -197 },
    [PONYTAIL_BODYPART_LIMB5] = { 0, 0, -158 },
};


/*
=================
Set up Vertical Cloth Chains
=================
*/
// Define each vertical cloth chain by first phys limb (pinned), chain length (number of phys
// limbs in chain, from first pinned phys limb to last unpinned limb), and first phys bone
// (from root limb to first pinned limb of that chain)
static const PhysLimbChain ponytail_chains[PONYTAIL_CHAIN_COUNT] = {
    {PONYTAIL_BODYPART_LIMB1, 5, PONYTAIL_BONE_ROOT_LIMB1, -1.f, 0.f, 0}
};


/*
=================
Colliders
=================
*/

// --- Neck collider ---
// Neck collider (PHYS_COLLIDER_CONSTANT)
// Settings: Default 
PhysSphereSettings ponytail_neckDefault = {
    .localOffset = {0.f, 0.f, 0.f},
    .tempRadius = NECK_COLLIDER_RADIUS
};
PhysSphereCollider neckSphereCollider = {0};    // Initialize all fields to 0

// Keep track of all the collider(s) in a table
PhysSphereColliderEntry ponytail_colliderEntries[] = {
    // Neck collider
    {
        .collider = &neckSphereCollider,
        .limbIndex = PLAYER_LIMB_HEAD,
        .behavior = PHYS_COLLIDER_CONSTANT,
        .defaultSettings = &ponytail_neckDefault,
        .altSettingsAndConditions = NULL,
        .altSettingsAndConditionsCount = 0
    }
};

// Number of collider entries for ponytail
int ponytail_colliderEntryCount = sizeof(ponytail_colliderEntries) / sizeof(ponytail_colliderEntries[0]);

// Every capsule connection (constant and situational) that may be used.
// Connections are active only when both endpoint spheres are enabled.
PhysSphereCollider* ponytail_potentialCapsulePairs[][2] = {
    { &neckSphereCollider, &neckSphereCollider }
};


/*
=================
Rotation Limits and Reset Settings
=================
*/

static const PhysChainRotationPreset ponytail_defaultRotation = {
    .resetAngle = PONYTAIL_RESET_ANGLE_DEFAULT,
    .upperChainLimAngle = PONYTAIL_DEFAULT_ROT_LIMIT,
    .lowerChainLimAngle = PONYTAIL_DEFAULT_ROT_LIMIT
};


/*
=================
Set up Physics Object Def for Ponytail
=================
*/
// This is used as a default setting for the ponytail physics object.
static const PhysObjectDef ponytail_physDef = {
    .chains = ponytail_chains,
    .chainCount = PONYTAIL_CHAIN_COUNT,
    .defaultJointPos = ponytail_defaultJointPos,
    .limbCount = PONYTAIL_BODYPART_MAX,
    .rootLimb = PONYTAIL_BODYPART_ROOT,
	.boneCount = PONYTAIL_BONE_MAX,
    .rootPosIndex = PONYTAIL_ROOT_POS,
    .rootRotIndex = PONYTAIL_ROOT_ROT,
    .baseMass = LIMB_MASS,
    .collisionRadius = PONYTAIL_LIMB_COLLIDER_RADIUS,
	.substeps = PONYTAIL_SUBSTEPS,
	.iterBudget = COLLISION_FACTOR,
	.exitSearchSteps = PONYTAIL_EXIT_SEARCH_STEPS,
	.maxYawDegrees = PONYTAIL_MAX_YAW,
    .playerAttachmentLimb = PLAYER_LIMB_HEAD,
    .rootXOffset = 32768,
    .negateRootZ = 0,
    .firstBoneRotation = PHYS_FIRST_BONE_ROTATE_FROM_PINNED,
    .gravity = GRAVITY,
    .solveOnResetFrame = 0,
    .defaultRotation = &ponytail_defaultRotation,
};


RECOMP_IMPORT("*", int recomp_printf(const char* fmt, ...));
RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char* key));


/***********************************************************************

	Ponytail Physics

***********************************************************************/

/*
=================
Set Ponytail as Custom Actor
=================
*/
// Sets profile for ponytail before registering it as actor
ActorProfile Ponytail_Profile = {
    ACTOR_ID_MAX,
    ACTORCAT_ITEMACTION,
    FLAGS,
    GAMEPLAY_KEEP,
    sizeof(Ponytail),
    Ponytail_Init,
    Ponytail_Destroy,
    Ponytail_Update,
    Ponytail_Draw,
};

s16 CUSTOM_ACTOR_PONYTAIL = ACTOR_ID_MAX;

/**
 * @brief Register ponytail as custom actor
 */
RECOMP_CALLBACK("*", recomp_on_init) void Ponytail_OnRecompInit() {
    CUSTOM_ACTOR_PONYTAIL = CustomActor_Register(&Ponytail_Profile);
}


/*
=================
Ponytail Init
=================
*/
Ponytail* gPlayerPonytail = NULL;
PlayState* gPlayStatePonytail = NULL;


/**
 * @brief Create custom actor for ponytail on player_init
 * 
 * @param thisx     Actor pointer
 * @param play      Current playstate
 */
RECOMP_HOOK("Player_Init") void Ponytail_on_player_init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_hairstyle") && gPlayerPonytail == NULL) {
        Actor_SpawnAsChildAndCutscene(&play->actorCtx, play, CUSTOM_ACTOR_PONYTAIL, 
                                    -367.0f, 0.0f, -245.0f, 0, 0x8000, 0, 0, 0, 0, 0);
    }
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
 * This function is primarily used to indicate if the ponytail chains need to be reset.
 * 
 * @param play      Current playstate
 * @param player    Player instance
 */
u8 Ponytail_IsInFirstPerson(PlayState* play, Player* player) {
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
 * @brief Initialize ponytail model and actor along with its limbs
 * 
 * This function initializes the ponytail model and its custom actor. When doing this, the function also takes the 
 * standardLimbs' positions of the ponytail model (gPonytailSkel.c/h) generated via Fast 64. These positions are then
 * stored into the phys limbs, which are used for verlet integration.
 * 
 * @param thisx     Actor
 * @param play      Current playstate
 */
void Ponytail_Init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_hairstyle")) {
        // Initialize ponytail's states
        Player* player = GET_PLAYER(play);
        Ponytail* this = (Ponytail*)thisx;
        this->actor.room = -1;
        this->wasTransformingIntoGiant = 0;
        this->wasGiant = 0;

        // Initialize the physics object state for ponytail.
        // Connect this ponytail's working data to its model definition.
        // The remaining members start at zero, including both readiness flags.
        this->physics = (PhysObject){
            .def = &ponytail_physDef,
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
            .colliderEntries = ponytail_colliderEntries,
            .colliderEntryCount = ponytail_colliderEntryCount,
            .potentialPairs = ponytail_potentialCapsulePairs,
            .potentialPairCount = sizeof(ponytail_potentialCapsulePairs) /
                sizeof(ponytail_potentialCapsulePairs[0]),
        };

        // Connect each physics index to the limb or bone stored on this ponytail.
        PhysObject_BindLimbsAndBones(&this->physics, this->limbs, this->bones);

        // Initialize with default reset and rotation angle limits.
        PhysObject_UpdateRotationSettings(&this->physics, player, 0, NULL);

        // Initialize settings for every sphere collider entry.
        PhysCol_InitSphereColliderEntries(ponytail_colliderEntries, ponytail_colliderEntryCount);

        // Initialize pointer to ponytail actor and playstate.
        gPlayerPonytail = this;
        gPlayStatePonytail = play;

        Actor_SetScale(&this->actor, 0.01f);
        SkelAnime_InitFlex(
            play,
            &this->skelAnime,
            &gPonytailSkel,
            NULL,
            this->jointTable,
            this->morphTable,
            GPONYTAILSKEL_NUM_LIMBS
        );

        // Verlet integration starts here
        Verlet_InitPhysPlayer(&gJackiePhysPlayer, player);
        PhysObject_Init(&this->physics, &this->actor, &player->actor, this->skelAnime.jointTable, 
            player->bodyPartsPos[PLAYER_BODYPART_HEAD], gJackiePhysPlayer.curr_vel);
    }
}


/**
 * @brief Reset the ponytail's phys limbs' position when Jackie's door opening animation plays.
 */
RECOMP_HOOK("Player_Door_Knob") void Ponytail_ResetOnDoorOpen(PlayState* play, Player* player,
    Actor* door) {
    // Ignore this if Jackie is not in human form and ponytail is not drawn.
    if (player != GET_PLAYER(play) || player->transformation != PLAYER_FORM_HUMAN ||
        gPlayerPonytail == NULL) {
        return;
    }

    // If Jackie is human and ponytail is being drawn, then make sure to reset ponytail shape.
    gPlayerPonytail->physics.needsReset = 1;
}


/*
=================
Ponytail Destroy
=================
*/
/**
 * @brief Destroy ponytail model and actor
 * 
 * @param thisx     Actor pointer
 * @param play      Current playstate
 */
void Ponytail_Destroy(Actor* thisx, PlayState* play) {
    gPlayerPonytail = NULL;
}


/*
=================
Ponytail Update
=================
*/

/**
 * @brief Select collider settings before Jackie is drawn.
 */
RECOMP_HOOK("Player_Draw") void Ponytail_on_Player_Draw(Actor* thisx, PlayState* play) {
    // Get player
    Player* player = GET_PLAYER(play);

    // If player is null, ponytail actor is null, or hairstyle is not set to "ponytail", then get out.
    if (thisx != &player->actor || gPlayerPonytail == NULL || !recomp_get_config_u32("change_hairstyle")) {
        return;
    }

    // Select collider settings before Jackie is drawn.
    PhysCol_ApplySphereColliderEntries(ponytail_colliderEntries, ponytail_colliderEntryCount, player);
}


/**
 * @brief Get player head limb's position and rotation values using matrix
 * 
 * @param play      Current playstate
 * @param limbIndex Current limb in player skeleton
 */
RECOMP_HOOK("Player_PostLimbDrawGameplay") void Ponytail_on_Player_PostLimbDrawGameplay(PlayState* play, 
    s32 limbIndex, Gfx** dList1, Gfx** dList2, Vec3s* rot, Actor* actor) {
    // Get player.
    Player* player = GET_PLAYER(play);

    // If player is null, ponytail is null, or hairstyle is not set to "ponytail", then get out.
    if (actor != &player->actor || gPlayerPonytail == NULL || !recomp_get_config_u32("change_hairstyle")) {
        return;
    }

    // Attach the ponytail to the limb specified in physdef (head limb here) and perform its physics
    PhysObject_OnPlayerLimbDraw(&gPlayerPonytail->physics, limbIndex);
}


/**
 * @brief Update draw state of ponytail based on current state of player
 * 
 * This function updates the draw state of the ponytail based on the player's current state. In other 
 * words, it assigns a variable (hideInFirstPerson) indicating whether the ponytail should be drawn or 
 * not based on the following states:
 * 
 * 1. C-Up First Person View:
 * 
 *      - If the camera is in first person mode AND is less than a specific distance away from the player's 
 *        head, then hide the ponytail
 * 
 * 2. Bow/Hookshot First Person View
 * 
 *      - If the player is in first person view with bow or hookshot And the camera is less than a specific
 *        distance away from the player's head, then hide the ponytail
 * 
 * 3. Transformed into non-human
 *      - If the player transforms into a non-human form (Deku, Goron, Zora, FD), then hide the ponytail
 * 
 * @param thisx Ponytail actor
 * @param play  Current playstate
 */
void Ponytail_Update(Actor* thisx, PlayState* play) {
    Player* player = GET_PLAYER(play);
    Ponytail* this = (Ponytail*)thisx;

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
    // Get reset positions of ponytail' phys limbs when transforming from non-human to human
    if (player->transformation != PLAYER_FORM_HUMAN) {
        this->physics.needsReset = 1;
    }

    /********************************
     First-Person Camera
    ********************************/
    // Keep a reset pending while Jackie is in first person.
    if (Ponytail_IsInFirstPerson(play, player)) {
        this->physics.needsReset = 1;
    }

    /********************************
     Transformation into Non-Human
    ********************************/
    // Remove ponytail when player transforms from human to non-human
    if (player->transformation != PLAYER_FORM_HUMAN && gPlayerPonytail != NULL &&
        player->actor.draw == NULL) {
        Actor_Kill(&this->actor);
        gPlayerPonytail = NULL;
        return;
    }
}


//=================
// Ponytail Draw
//=================

/**
 * @brief Update the ponytail physics and draw its skeleton after the player finishes drawing.
 *
 * The player's limb draw hooks capture the torso pose and collider positions used by the ponytail. This hook 
 * runs when Player_Draw returns, so the physics update can use the attachment and collider data from the 
 * current draw.
 *
 * On an eligible, unpaused draw, calculate the net force from Jackie's movement and gravity.
 * PhysObject_UpdateBodyPartsPos then handles any requested reset, positions the root and pinned limbs from the 
 * torso pose, prepares the active colliders, and solves the ponytail chains. If the chains were rebuilt and 
 * solved, clear the pending animation-end reset preset. A skipped update leaves the preset available for the 
 * next rebuild attempt.
 *
 * Once the simulation history is ready, rotate the ponytail's skeleton joints from the simulated bone positions 
 * and draw the model. While paused, draw the last pose without advancing the simulation. First-person bow or 
 * hookshot use hides the ponytail and requests a reset for the next eligible physics update.
 */
RECOMP_HOOK_RETURN("Player_Draw") void main_Draw_Ponytail_with_Physics(void) {
    // Only draw when mod's config indicates that ponytail needs to be drawn instead of 'default'
    if (!recomp_get_config_u32("change_hairstyle") || gPlayerPonytail == NULL || gPlayStatePonytail == NULL) {
        return;
    }
    
    // Call player and ponytail's current state
    Player* player = GET_PLAYER(gPlayStatePonytail);
    PlayState* play = gPlayStatePonytail;
    
    // Only draw when human and not transforming into non-human form
    if (recomp_get_config_u32("change_hairstyle") && gPlayerPonytail != NULL &&
        player->transformation == PLAYER_FORM_HUMAN && player->actor.draw != NULL && 
        !(player->stateFlags2 & PLAYER_STATE2_20000000)) {
        Ponytail* this = gPlayerPonytail;

        // Don't draw ponytail while in first person view with bow or hookshot
        if (Ponytail_IsInFirstPerson(play, player)) {
            this->physics.needsReset = 1;
            return;
        }

        // Update ponytail physics only when game is not paused or in transition state into pause menu
        if (play->pauseCtx.state == 0) {
            // Prepare colliders for this frame.
            PhysSphereCollider* activePairs[PONYTAIL_CAPSULE_CAPACITY][2];

            // Update the physics limbs and rotate the actual ponytail actor's skeleton joints based on physics.
            PhysObjectFrameResult frameResult = PhysObject_UpdatePose(&this->physics, &this->actor, player, 
                &gJackiePhysPlayer, this->skelAnime.jointTable, activePairs);

            if (frameResult == PHYS_OBJECT_FRAME_SKIPPED) {
                return;
            }
        }

        // Draw Ponytail with all the physics-based rotations and with visual game states (e.g. blinking effect).
        CustomPlayerActor_DrawFlexOpa(play, player, &this->actor, &this->skelAnime);
    }
}


/**
 * @brief Function unused; use main_Draw_Ponytail_with_Physics() instead.
 * 
 * All drawing functionality has been moved to main_Draw_Ponytail_with_Physics() due to this function not 
 * firing during the Song of Time, Inverted Song of Time, Double Song of Time cutscenes.
 * 
 * In other words, the ponytail does not get drawn for the frame during these cutscenes, removing them from 
 * the game during the cutscene.
 */
void Ponytail_Draw(Actor* thisx, PlayState* play) {
    
}