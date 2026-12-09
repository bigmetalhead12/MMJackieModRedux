/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Applying verlet integration to each limb of Jackie's overcoat model
    and then drawing them to Majora's Mask recomp

========================================================================
*/

#include "z_overcoat.h"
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
#define LIMB_MASS   0.2f
#define PINNED      1
#define NOT_PINNED  0
#define COLLISION_FACTOR    50

#define OVERCOAT_SIDE_ROW_COUNT 8
#define OVERCOAT_SIDE_CONNECTION_COUNT ((OVERCOAT_CHAIN_COUNT - 1) * OVERCOAT_SIDE_ROW_COUNT)
#define OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT 3
#define OVERCOAT_EXIT_SEARCH_STEPS 10
#define OVERCOAT_SUBSTEPS 3
#define OVERCOAT_SIDE_BASE_SLACK  0.05f
#define OVERCOAT_SIDE_ROW_SLACK   0.15f


/*
=================
Collider Macros
=================
*/
// Permanent Colliders
// These colliders will run for all animations of Jackie
#define OVERCOAT_LIMB_COLLIDER_RADIUS   0.3f
#define LEFTTHIGH_COLLIDER_DEFAULT_RADIUS 3.9f
#define RIGHTTHIGH_COLLIDER_DEFAULT_RADIUS 3.9f
#define LEFTTHIGH_FRONT_COLLIDER_DEFAULT_RADIUS 3.75f
#define RIGHTTHIGH_FRONT_COLLIDER_DEFAULT_RADIUS 3.75f
#define LEFTLEG_COLLIDER_DEFAULT_RADIUS 3.3f
#define RIGHTLEG_COLLIDER_DEFAULT_RADIUS 3.3f

// Temperorary Settings for Permanent Colliders
// These radii values are used for existing colliders
#define LEFTTHIGH_COLLIDER_FAST_RIDE_RADIUS 4.f
#define RIGHTTHIGH_COLLIDER_FAST_RIDE_RADIUS 4.f
#define LEFTLEG_COLLIDER_FAST_RIDE_RADIUS 2.f
#define RIGHTLEG_COLLIDER_FAST_RIDE_RADIUS 2.f

// Temporary Colliders
// These colliders only run for specific animations
#define TORSO_COLLIDER_DEFAULT_RADIUS 4.0f
#define TORSO_COLLIDER_SMALL_RADIUS 2.f
#define ROLL_COLLIDER_DEFAULT_RADIUS 4.5f


/*
=================
Reset Angle Macros
=================
*/
// Reset presets in degrees
// 0 is directly outward from the torso, positive is up, negative is down.

// Reset at start of animation
#define OVERCOAT_RESET_ANGLE_DEFAULT        -15.0f
#define OVERCOAT_RESET_ANGLE_EPONA_RIDING   30.0f
#define OVERCOAT_RESET_ANGLE_EPONA_MOUNT_END    -25.0f
#define OVERCOAT_RESET_ANGLE_KAMARO         30.0f
#define OVERCOAT_RESET_ANGLE_TRANSFORM      -30.0f
#define OVERCOAT_RESET_ANGLE_SPIN_ATTACK    15.f
#define OVERCOAT_RESET_ANGLE_SPIN_ATTACK_CANCEL     0.f
#define OVERCOAT_RESET_ANGLE_REBOUND_END            -15.f
#define OVERCOAT_RESET_ANGLE_SPOTLIGHT      0.f
#define OVERCOAT_RESET_ANGLE_TAKE_GIANT_MASK_OFF    -5.f

// Reset after end of animation
#define OVERCOAT_RESET_ANGLE_ROLL_END           -30.f
#define OVERCOAT_RESET_ANGLE_CLIMB_LEDGE_END    -15.0f


/*
=================
Rotation Angle Limit Macros
=================
*/
// Set the rotational limit of the overcoat chains

// Set rotational limit at start of animation
#define OVERCOAT_DEFAULT_ROT_LIMIT  0.f
#define OVERCOAT_KAMARO_UPPER_ROT_LIMIT 89.f
#define OVERCOAT_KAMARO_LOWER_ROT_LIMIT 89.f
#define OVERCOAT_EPONA_UPPER_ROT_LIMIT  30.f
#define OVERCOAT_EPONA_LOWER_ROT_LIMIT  30.f
#define OVERCOAT_EPONA_MOUNT_END_UPPER_ROT_LIMIT    30.f
#define OVERCOAT_EPONA_MOUNT_END_LOWER_ROT_LIMIT    30.f
#define OVERCOAT_SPIN_ATTACK_UPPER_ROT_LIMIT        89.f
#define OVERCOAT_SPIN_ATTACK_LOWER_ROT_LIMIT        89.f
#define OVERCOAT_REBOUND_END_UPPER_ROT_LIMIT        0.f
#define OVERCOAT_REBOUND_END_LOWER_ROT_LIMIT        0.f
#define OVERCOAT_SPOTLIGHT_UPPER_ROT_LIMIT      0.f
#define OVERCOAT_SPOTLIGHT_LOWER_ROT_LIMIT      0.f
#define OVERCOAT_TAKE_GIANT_MASK_OFF_UPPER_ROT_LIMIT    89.f
#define OVERCOAT_TAKE_GIANT_MASK_OFF_LOWER_ROT_LIMIT    89.f

// Set rotational limit after end of animation
#define OVERCOAT_ROLL_END_UPPER_ROT_LIMIT -30.f
#define OVERCOAT_ROLL_END_LOWER_ROT_LIMIT -30.f
#define OVERCOAT_CLIMB_LEDGE_END_UPPER_ROT_LIMIT -15.f
#define OVERCOAT_CLIMB_LEDGE_END_LOWER_ROT_LIMIT -15.f


/*
=================
Skip Physics Simulation at Specified Y-Rotation
=================
*/
// Jackie's turns larger than this per frame are partly carried rigidly instead of simulated.
#define OVERCOAT_MAX_YAW	75.f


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
// These macros are set up instead of an enum of overcoat limbs due to only two entries
// of jointtable being relevant, with only one of the two being actually used
#define OVERCOAT_ROOT_POS 0     // Overcoat's Root bone (position)
#define OVERCOAT_ROOT_ROT 1     // Overcoat's Root bone (rotation)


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

static u8 Overcoat_WasTakingGiantMaskOffInPrevFrame = 0;

// For detecting when Jackie does the Kamaro dance
extern LinkAnimationHeader gPlayerAnim_alink_dance_loop;

static u8 Overcoat_WasKamaroDancingInPrevFrame = 0;

// For mounting Epona animations
// Due to a position adjustment of Jackie in jackie_code.c, the reset holds a brief window after 
// mounting ends so the saddle position snap doesn't fling the overcoat sideways into the thighs.
extern LinkAnimationHeader gPlayerAnim_cl_uma_leftup;
extern LinkAnimationHeader gPlayerAnim_cl_uma_rightup;

static u8 Overcoat_WasMountingEponaInPrevFrame = 0;
static u8 Overcoat_EponaMountResetFrames = 0;       // For helping with keeping track of window

// For detecting Jackie's specific animations while riding Epona
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_slowrun;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_fastrun;

static u8 Overcoat_WasFastRidingInPrevFrame = 0;

// For rolling animation
extern LinkAnimationHeader gPlayerAnim_link_normal_landing_roll_free;
extern LinkAnimationHeader gPlayerAnim_link_normal_landing_roll;
extern LinkAnimationHeader gPlayerAnim_link_fighter_landing_roll_long;

static u8 Overcoat_WasRollingInPrevFrame = 0;   // For tracking if Jackie was rolling in prev frame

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

// For spin attack animation
extern LinkAnimationHeader gPlayerAnim_link_fighter_rolling_kiru;   // 1 handed sword
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lrolling_kiru;  // 2 handed sword

// For spin attack cancel animation
extern LinkAnimationHeader gPlayerAnim_link_fighter_power_kiru_wait_end;    // 1h
extern LinkAnimationHeader gPlayerAnim_link_fighter_Lpower_kiru_wait_end;   // 2h

// For sword attack rebound for both 1H and 2H swords (hitting a boulder/wall)
extern LinkAnimationHeader gPlayerAnim_link_fighter_rebound;
extern LinkAnimationHeader gPlayerAnim_link_fighter_reboundR;
extern LinkAnimationHeader gPlayerAnim_link_fighter_rebound_long;
extern LinkAnimationHeader gPlayerAnim_link_fighter_rebound_longR;

static u8 Overcoat_WasSwordReboundingInPrevFrame = 0;

// For Garo Master self-destruct / covering eyes from bright light
extern LinkAnimationHeader gPlayerAnim_spotlight;
extern LinkAnimationHeader gPlayerAnim_spotlight_wait;

static u8 Overcoat_WasCoveringEyesInPrevFrame = 0;

// For climbing up from ledge
extern LinkAnimationHeader gPlayerAnim_link_normal_fall_up;         // 1h sword in hand
extern LinkAnimationHeader gPlayerAnim_link_normal_fall_up_free;    // no sword in hand

static u8 Overcoat_WasClimbingInPrevFrame  = 0; // For tracking if Jackie was climbing in prev frame

// Epona riding animations
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_walk_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_slowrun_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_anim_fastrun_muti;
extern LinkAnimationHeader gPlayerAnim_link_uma_stop_muti;


/*
=================
Set up overcoat's joint offsets
=================
*/
// Based on the Fast64 export of gOvercoatSkel.c, indexed by overcoat phys limb.
static const Vec3s overcoat_defaultJointPos[OVERCOAT_BODYPART_MAX] = {
    [OVERCOAT_BODYPART_BACKLIMB_A] = { 0, -32, -319 },
    [OVERCOAT_BODYPART_BACKLIMB_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_BACKLIMB_C] = { 0, 0, -223 },
    [OVERCOAT_BODYPART_BACKLIMB_D] = { 0, 0, -223 },
    [OVERCOAT_BODYPART_BACKLIMB_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_BACKLIMB_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_BACKLIMB_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_BACKLIMB_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_BACKLIMB_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB0_A] = { -144, -32, 317 },
    [OVERCOAT_BODYPART_LEFTLIMB0_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_C] = { 0, 0, -223 },
    [OVERCOAT_BODYPART_LEFTLIMB0_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB0_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB1_A] = { 168, -31, 335 },
    [OVERCOAT_BODYPART_LEFTLIMB1_B] = { 0, 0, -223 },
    [OVERCOAT_BODYPART_LEFTLIMB1_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB1_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB2_A] = { 225, -32, 240 },
    [OVERCOAT_BODYPART_LEFTLIMB2_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB2_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB3_A] = { 282, -32, 145 },
    [OVERCOAT_BODYPART_LEFTLIMB3_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB3_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB4_A] = { 338, -32, 51 },
    [OVERCOAT_BODYPART_LEFTLIMB4_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB4_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB5_A] = { 395, -32, -44 },
    [OVERCOAT_BODYPART_LEFTLIMB5_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_I] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_J] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_K] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB5_L] = { 0, 0, -188 },

    [OVERCOAT_BODYPART_LEFTLIMB6_A] = { 335, -32, -139 },
    [OVERCOAT_BODYPART_LEFTLIMB6_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB6_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB7_A] = { 275, -32, -236 },
    [OVERCOAT_BODYPART_LEFTLIMB7_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB7_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB8_A] = { 218, -32, -325 },
    [OVERCOAT_BODYPART_LEFTLIMB8_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB8_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_LEFTLIMB9_A] = { 107, -31, -322 },
    [OVERCOAT_BODYPART_LEFTLIMB9_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_LEFTLIMB9_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB0_A] = { 144, -31, 335 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB0_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB1_A] = { -168, -31, 335 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB1_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB2_A] = { -225, -32, 240 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB2_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB3_A] = { -282, -32, 145 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB3_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB4_A] = { -338, -32, 51 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB4_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB5_A] = { -395, -32, -44 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_I] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_J] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_K] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB5_L] = { 0, 0, -188 },

    [OVERCOAT_BODYPART_RIGHTLIMB6_A] = { -335, -32, -139 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB6_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB7_A] = { -275, -32, -236 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB7_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB8_A] = { -218, -32, -325 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB8_I] = { 0, 0, -224 },

    [OVERCOAT_BODYPART_RIGHTLIMB9_A] = { -107, -31, -322 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_B] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_C] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_D] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_E] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_F] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_G] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_H] = { 0, 0, -224 },
    [OVERCOAT_BODYPART_RIGHTLIMB9_I] = { 0, 0, -224 },
};


/*
=================
Set up Vertical Cloth Chains
=================
*/
// Define each vertical cloth chain by first phys limb (pinned), chain length (number of phys
// limbs in chain, from first pinned phys limb to last unpinned limb), and first phys bone
// (from root limb to first pinned limb of that chain)
static const PhysLimbChain cloth_chains[OVERCOAT_CHAIN_COUNT] = {
    {OVERCOAT_BODYPART_LEFTLIMB0_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB0_A,   1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB1_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB1_A,   1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB2_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB2_A,   1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB3_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB3_A,   1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB4_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB4_A,   1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB5_A,  12, OVERCOAT_BONE_ROOT_LEFTLIMB5_A,   0.f,  1.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB6_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB6_A,  -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB7_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB7_A,  -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB8_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB8_A,  -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_LEFTLIMB9_A,   9, OVERCOAT_BONE_ROOT_LEFTLIMB9_A,  -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },

    {OVERCOAT_BODYPART_BACKLIMB_A,    9, OVERCOAT_BONE_ROOT_BACKLIMB_A,   -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },

    {OVERCOAT_BODYPART_RIGHTLIMB9_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB9_A, -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB8_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB8_A, -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB7_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB7_A, -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB6_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB6_A, -1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB5_A, 12, OVERCOAT_BONE_ROOT_RIGHTLIMB5_A,  0.f, -1.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB4_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB4_A,  1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB3_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB3_A,  1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB2_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB2_A,  1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB1_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB1_A,  1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT },
    {OVERCOAT_BODYPART_RIGHTLIMB0_A,  9, OVERCOAT_BONE_ROOT_RIGHTLIMB0_A,  1.f,  0.f, OVERCOAT_NUM_BONES_WITH_NO_INWARD_ROT }
};


static PhysSideConnection overcoat_sideConnections[OVERCOAT_SIDE_CONNECTION_COUNT];


/**
 * @brief Set up the sideways connections between neighboring overcoat chains.
 *
 * Each connection joins two phys limbs in the same row of neighboring chains. Their positions in the 
 * default pose determine how far apart they can stretch, with more stretch allowed toward the bottom 
 * of the coat.
 *
 * Distances are stored at the model's original size. PhysSim_SolveFrame applies the actor's scale
 * when solving the sideways distance limit at each substep.
 *
 * @param gPhysLimbs    Overcoat's array of phys limb pointers
 */
static void Overcoat_InitSideConnections(PhysLimb* gPhysLimbs[]) {
    int connectionIndex = 0;

    // Stop at the last neighboring pair so the front opening stays open.
    for (int chain = 0; chain < OVERCOAT_CHAIN_COUNT - 1; chain++) {
        Vec3f defaultPosA = { 0.f, 0.f, 0.f };
        Vec3f defaultPosB = { 0.f, 0.f, 0.f };

        for (int row = 0; row <= OVERCOAT_SIDE_ROW_COUNT; row++) {
            s16 limbA = cloth_chains[chain].startLimb + row;
            s16 limbB = cloth_chains[chain + 1].startLimb + row;
            Vec3s offsetA = gPhysLimbs[limbA]->default_jointPos;
            Vec3s offsetB = gPhysLimbs[limbB]->default_jointPos;

            // Each default joint position is relative to its parent. Add the offsets through this 
            // row to get both positions relative to the root.
            defaultPosA.x += offsetA.x;
            defaultPosA.y += offsetA.y;
            defaultPosA.z += offsetA.z;
            defaultPosB.x += offsetB.x;
            defaultPosB.y += offsetB.y;
            defaultPosB.z += offsetB.z;

            // The pinned anchors contribute to the positions of all rows below them, but the anchors 
            // themselves do not need a sideways connection.
            if (row == 0) {
                continue;
            }

            f32 restDistance = Math_Vec3f_DistXYZ(&defaultPosA, &defaultPosB);
            f32 allowedStretch = 1.f + OVERCOAT_SIDE_BASE_SLACK + row * OVERCOAT_SIDE_ROW_SLACK;

            PhysSideConnection* connection = &overcoat_sideConnections[connectionIndex++];
            connection->limbA = limbA;
            connection->limbB = limbB;
            connection->maxDistance = restDistance * allowedStretch;
        }
    }
}


/*
=================
Colliders
=================
*/

/**
 * @brief Check if Jackie is riding Epona at fast speed or spurring Epona
 * 
 * This function checks Jackie's current animation while riding Epona and checks if any anim related
 * to riding Epona fast or spurring Epona is currently playing.
 * 
 * This function is primarily used to change the leg colliders' positions and sizes based on the
 * current animation of Jackie while on Epona. Because the adjusted positions and sizes of the colliders
 * are planned to be the same for both cases (fast riding and spurring), there is only one flag for
 * both cases.
 * 
 * This function is an example of marking the current playing animation with a flag to help codebase
 * changing the collider's position or radius when certain animation(s) is playing.
 * 
 * @param player    Current player instance
 */
u8 Overcoat_IsFastRidingOrSpurring(Player* player) {
    /********************************
     Detect fast riding
    ********************************/
    // If Jackie is not riding on Epona (PLAYER_STATE1_800000), then return 0 (false)
    if (!(player->stateFlags1 & PLAYER_STATE1_800000)) {
        return 0;
    }

    // If Jackie is riding Epona fast, then return 1 (true)
    if (player->skelAnime.animation == &gPlayerAnim_link_uma_anim_fastrun) {
        return 1;
    }


    /********************************
     Detect spurring
    ********************************/
    // Check if Jackie is spurring Epona currently.
    // This flag is mostly important due to the way the upper body's animation pointers work.
    // Normally, only the next if case would be necessary to catch upper body animations that involves
    // spurring Epona. However, I think the upper body animation pointer is still pointing at a spurring
    // animation even when the spurring has ended.
    // When riding Epona, Player_Action_52, which is the riding action, indicates spurring by setting
    // player->av1.actionVar1 to 1. However, it is set to 0 when spurring is not occuring. This is the
    // most accurate way to check if the spurring is occuring or not.
    if (player->av1.actionVar1 == 0) {
        return 0;
    }

    // Jackie is spurring Epona at this point. Check if any of these animations are playing while Jackie
    // is spurring Epona and return 1 (true) if this is happening.
    if (player->skelAnimeUpper.animation == &gPlayerAnim_link_uma_anim_walk_muti ||
        player->skelAnimeUpper.animation == &gPlayerAnim_link_uma_anim_slowrun_muti ||
        player->skelAnimeUpper.animation == &gPlayerAnim_link_uma_anim_fastrun_muti ||
        player->skelAnimeUpper.animation == &gPlayerAnim_link_uma_stop_muti) {
        return 1;
    }

    // If none of the animations are matches while Jackie is spurring, then return 0 (false)
    return 0;
}


/**
 * @brief Check whether Jackie is performing the Kamaro dance.
 * 
 * The function is primarily used to change a torso collider's size during the duration of the Kamaro
 * dance. This function is also used to change the reset and rotation limit of the overcoat chains
 * during the duration of the Kamaro dance.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsKamaroDancing(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_alink_dance_loop);
}


/**
 * @brief Check whether Jackie is currently climbing onto Epona from either side.
 *
 * @param player  Player whose full-body animation is being checked
 *
 * @return 1 while either mount animation is playing, or 0 otherwise.
 */
u8 Overcoat_IsMountingEpona(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_cl_uma_leftup ||
            player->skelAnime.animation == &gPlayerAnim_cl_uma_rightup);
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
 * This function is primarily used to indicate if the overcoat chains need to be reset.
 * 
 * @param play      Current playstate
 * @param player    Player instance
 */
u8 Overcoat_IsInFirstPerson(PlayState* play, Player* player) {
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
 * @brief Check whether Jackie is currently rolling.
 * 
 * This function is used to add a torso collider size during the rolling animation.
 * 
 * This function also is used to later reset the overcoat chains if the roll animation ends, which 
 * serves as an example for performing resets when an animation ends rather than when an animation 
 * begins.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsRolling(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_link_normal_landing_roll_free || 
            player->skelAnime.animation == &gPlayerAnim_link_normal_landing_roll ||
            player->skelAnime.animation == &gPlayerAnim_link_fighter_landing_roll_long);
}


/**
 * @brief Check whether Jackie is currently climbing from ledge.
 * 
 * This function also is used to later reset the overcoat chains if the roll animation ends, which 
 * serves as an example for performing resets when an animation ends rather than when an animation 
 * begins.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsClimbingFromLedge(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_link_normal_fall_up ||
            player->skelAnime.animation == &gPlayerAnim_link_normal_fall_up_free);
}


/**
 * @brief Check whether Jackie is currently doing a forward stab (for both 1h and 2h swords)
 * 
 * This function is used to add a torso collider size during the stab animation.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsForwardStabbing(Player* player) {
    static LinkAnimationHeader* const stabAnimations[] = {
        // One-handed stab and recovery.
        &gPlayerAnim_link_fighter_pierce_kiru,
        &gPlayerAnim_link_fighter_pierce_kiru_end,
        &gPlayerAnim_link_anchor_pierce_kiru_endR,

        // One-handed stab combo and recovery.
        &gPlayerAnim_link_fighter_pierce_kiru_finsh,
        &gPlayerAnim_link_fighter_pierce_kiru_finsh_end,
        &gPlayerAnim_link_anchor_pierce_kiru_finsh_endR,

        // Two-handed stab and recovery.
        &gPlayerAnim_link_fighter_Lpierce_kiru,
        &gPlayerAnim_link_fighter_Lpierce_kiru_end,
        &gPlayerAnim_link_anchor_Lpierce_kiru_endL,

        // Two-handed stab combo and recovery.
        &gPlayerAnim_link_fighter_Lpierce_kiru_finsh,
        &gPlayerAnim_link_fighter_Lpierce_kiru_finsh_end,
        &gPlayerAnim_link_anchor_Lpierce_kiru_finsh_endR
    };

    int animationCount = sizeof(stabAnimations) / sizeof(stabAnimations[0]);

    for (int i = 0; i < animationCount; i++) {
        if (player->skelAnime.animation == stabAnimations[i]) {
            return 1;
        }
    }

    return 0;
}


/**
 * @brief Check whether Jackie is currently doing a spin attack.
 * 
 * The function is primarily used to change a torso collider's size during the duration of the Kamaro
 * dance. This function is also used to change the reset and rotation limit of the overcoat chains 
 * during the duration of the Kamaro dance.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsSpinAttacking(Player* player) {
    return ((player->skelAnime.animation == &gPlayerAnim_link_fighter_rolling_kiru ||
             player->skelAnime.animation == &gPlayerAnim_link_fighter_Lrolling_kiru));
}


/**
 * @brief Check whether Jackie is currently rebounding after hitting boulder with sword (1H or 2H)
 * 
 * @param player  Player whose full-body animation is being checked
 *
 * @return 1 while rebound animation is playing, or 0 otherwise.
 */
u8 Overcoat_IsSwordRebounding(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_link_fighter_rebound ||
            player->skelAnime.animation == &gPlayerAnim_link_fighter_reboundR ||
            player->skelAnime.animation == &gPlayerAnim_link_fighter_rebound_long ||
            player->skelAnime.animation == &gPlayerAnim_link_fighter_rebound_longR);
}


/**
 * @brief Check whether Jackie is currently covering her eyes from Garo Master SD or spotlight
 * 
 * @param player  Player whose full-body animation is being checked
 *
 * @return 1 while rebound animation is playing, or 0 otherwise.
 */
u8 Overcoat_IsCoveringEyes(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_spotlight ||
            player->skelAnime.animation == &gPlayerAnim_spotlight_wait);
}


/**
 * @brief Check whether Jackie is currently taking off transformation mask.
 * 
 * This function resets the overcoat chains at the beginning part of the animation where Jackie
 * takes off the Giant's Mask, specifically, since the Giant's Mask is not considered a nonhuman-to-
 * human transformation.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsTakingGiantMaskOff(Player* player) {
    return (player->skelAnime.animation == &gPlayerAnim_cl_maskoff);
}


/**
 * @brief Check whether Jackie is currently canceling a spin attack and returning to idle.
 * 
 * The function is primarily used to change a torso collider's size during the duration of the Kamaro
 * dance. This function is also used to change the reset and rotation limit of the overcoat chains 
 * during the duration of the Kamaro dance.
 * 
 * @param player    Player instance
 */
u8 Overcoat_IsSpinAttackCanceling(Player* player) {
    return ((player->skelAnime.animation == &gPlayerAnim_link_fighter_power_kiru_wait_end ||
             player->skelAnime.animation == &gPlayerAnim_link_fighter_Lpower_kiru_wait_end));
}

// --- Left thigh colliders ---
// Left thigh back collider (PHYS_COLLIDER_SWITCH_SETTINGS_WHEN)
// Settings: Default 
PhysSphereSettings overcoat_leftBackThighDefault = {
    .localOffset = {0.f, 175.f, -40.f},
    .tempRadius = LEFTTHIGH_COLLIDER_DEFAULT_RADIUS
};
// Settings: Special case left thigh back collider settings that gets activated instead when riding Epona
PhysSphereSettings overcoat_leftBackThighRiding = {
    .localOffset = {-550.f, 200.f, -50.f},
    .tempRadius = LEFTTHIGH_COLLIDER_FAST_RIDE_RADIUS
};
PhysColliderCondition overcoat_fastRidingCondition = {
    .customCheck = Overcoat_IsFastRidingOrSpurring
};
PhysSphereAltSettingsAndCondition overcoat_leftBackThighAlternatives[] = {
    // Condition pair #1: Custom setting for lefthighbackcollider when fast riding Epona
    {
        .settings = &overcoat_leftBackThighRiding,
        .condition = &overcoat_fastRidingCondition
    }
};
PhysSphereCollider overcoat_leftThighBackCollider = {0};    // Initialize all fields to 0

// Left thigh front collider (PHYS_COLLIDER_DISAPPEAR_WHEN)
// Settings: Default
PhysSphereSettings overcoat_leftFrontThighDefault = {
    .localOffset = {0.f, -100.f, -30.f},
    .tempRadius = LEFTTHIGH_FRONT_COLLIDER_DEFAULT_RADIUS
};
// Setting: On by default, but disappears when fast riding Epona
PhysSphereAltSettingsAndCondition overcoat_frontThighDisableConditions[] = {
    // Condition pair #1: Disable during fast riding or spurring Epona
    // No replacement settings are needed for disappearance.
    {
        .settings = NULL,
        .condition = &overcoat_fastRidingCondition
    }
};
PhysSphereCollider overcoat_leftThighFrontCollider = {0};


// --- Right thigh colliders ---
// Right thigh back collider (PHYS_COLLIDER_SWITCH_SETTINGS_WHEN)
// Settings: Default
PhysSphereSettings overcoat_rightBackThighDefault = {
    .localOffset = {0.f, 175.f, 40.f},
    .tempRadius = RIGHTTHIGH_COLLIDER_DEFAULT_RADIUS
};
// Settings: Special case left thigh back collider settings that gets activated instead when riding Epona
PhysSphereSettings overcoat_rightBackThighRiding = {
    .localOffset = {-550.f, 200.f, 50.f},
    .tempRadius = RIGHTTHIGH_COLLIDER_FAST_RIDE_RADIUS
};
PhysSphereAltSettingsAndCondition overcoat_rightBackThighAlternatives[] = {
    // Condition pair #1: Custom setting for rightthighbackcollider when fast riding Epona
    {
        .settings = &overcoat_rightBackThighRiding,
        .condition = &overcoat_fastRidingCondition
    }
};
PhysSphereCollider overcoat_rightThighBackCollider = {0};

// Right thigh front collider (PHYS_COLLIDER_DISAPPEAR_WHEN)
// Settings: Default
PhysSphereSettings overcoat_rightFrontThighDefault = {
    .localOffset = {0.f, -100.f, 30.f},
    .tempRadius = RIGHTTHIGH_FRONT_COLLIDER_DEFAULT_RADIUS
};
// Uses overcoat_frontThighDisableConditions, defined above.
PhysSphereCollider overcoat_rightThighFrontCollider = {0};


// --- Left leg collider ---
// Left leg collider (PHYS_COLLIDER_SWITCH_SETTINGS_WHEN)
// Settings: Default
PhysSphereSettings overcoat_leftLegDefault = {
    .localOffset = {0.f, -70.f, 0.f},
    .tempRadius = LEFTLEG_COLLIDER_DEFAULT_RADIUS
};
// Settings: Used during fast riding or spurring Epona
PhysSphereSettings overcoat_leftLegRiding = {
    .localOffset = {500.f, 800.f, -1000.f},
    .tempRadius = LEFTLEG_COLLIDER_FAST_RIDE_RADIUS
};
PhysSphereAltSettingsAndCondition overcoat_leftLegAlternatives[] = {
    // Setting and condition pair #1: Fast riding or spurring Epona
    {
        .settings = &overcoat_leftLegRiding,
        .condition = &overcoat_fastRidingCondition
    }
};
PhysSphereCollider overcoat_leftLegCollider = {0};


// --- Right leg collider ---
// Right leg collider (PHYS_COLLIDER_SWITCH_SETTINGS_WHEN)
// Settings: Default
PhysSphereSettings overcoat_rightLegDefault = {
    .localOffset = {0.f, -70.f, 0.f},
    .tempRadius = RIGHTLEG_COLLIDER_DEFAULT_RADIUS
};
// Settings: Used during fast riding or spurring Epona
PhysSphereSettings overcoat_rightLegRiding = {
    .localOffset = {500.f, 800.f, 1000.f},
    .tempRadius = RIGHTLEG_COLLIDER_FAST_RIDE_RADIUS
};
PhysSphereAltSettingsAndCondition overcoat_rightLegAlternatives[] = {
    // Setting and condition pair #1: Fast riding or spurring Epona
    {
        .settings = &overcoat_rightLegRiding,
        .condition = &overcoat_fastRidingCondition
    }
};
PhysSphereCollider overcoat_rightLegCollider = {0};


// --- Torso collider ---
// Torso collider (PHYS_COLLIDER_SWITCH_SETTINGS_WHEN)
// Settings: Default
PhysSphereSettings overcoat_torsoDefault = {
    .localOffset = {0.f, 0.f, 0.f},
    .tempRadius = TORSO_COLLIDER_DEFAULT_RADIUS
};
// Settings: Smaller torso during Kamaro dancing or spin attacks
PhysSphereSettings overcoat_torsoSmall = {
    .localOffset = {0.f, 0.f, 0.f},
    .tempRadius = TORSO_COLLIDER_SMALL_RADIUS
};
PhysColliderCondition overcoat_kamaroCondition = {
    .customCheck = Overcoat_IsKamaroDancing
};
PhysColliderCondition overcoat_spinAttackCondition = {
    .customCheck = Overcoat_IsSpinAttacking
};
PhysSphereAltSettingsAndCondition overcoat_torsoAlternatives[] = {
    // Setting and condition pair #1: Use small torso settings during Kamaro dancing.
    {
        .settings = &overcoat_torsoSmall,
        .condition = &overcoat_kamaroCondition
    },
    // Setting and condition pair #2: Use small torso settings during spin attacks.
    {
        .settings = &overcoat_torsoSmall,
        .condition = &overcoat_spinAttackCondition
    }
};
PhysSphereCollider overcoat_torsoCollider = {0};


// --- Extra torso-area collider ---
// Settings: Used while rolling or performing a forward stab
// The collider entry has defaultSettings = NULL.
PhysSphereSettings overcoat_rollSettings = {
    .localOffset = {-600.f, 0.f, 0.f},
    .tempRadius = ROLL_COLLIDER_DEFAULT_RADIUS
};
PhysColliderCondition overcoat_rollingCondition = {
    .customCheck = Overcoat_IsRolling
};
PhysColliderCondition overcoat_forwardStabCondition = {
    .customCheck = Overcoat_IsForwardStabbing
};
PhysSphereAltSettingsAndCondition overcoat_rollAlternatives[] = {
    // Setting and condition pair #1: Enable during rolling.
    {
        .settings = &overcoat_rollSettings,
        .condition = &overcoat_rollingCondition
    },
    // Setting and condition pair #2: Enable during forward stabbing.
    {
        .settings = &overcoat_rollSettings,
        .condition = &overcoat_forwardStabCondition
    }
};
PhysSphereCollider overcoat_rollCollider = {0};


// Keep track of all the colliders in a table
PhysSphereColliderEntry overcoat_colliderEntries[] = {
    // Left thigh back collider
    {
        .collider = &overcoat_leftThighBackCollider,
        .limbIndex = PLAYER_LIMB_LEFT_THIGH,
        .behavior = PHYS_COLLIDER_SWITCH_SETTINGS_WHEN,

        .defaultSettings = &overcoat_leftBackThighDefault,
        .altSettingsAndConditions = overcoat_leftBackThighAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_leftBackThighAlternatives)
            / sizeof(overcoat_leftBackThighAlternatives[0])
    },

    // Right thigh back collider
    {
        .collider = &overcoat_rightThighBackCollider,
        .limbIndex = PLAYER_LIMB_RIGHT_THIGH,
        .behavior = PHYS_COLLIDER_SWITCH_SETTINGS_WHEN,

        .defaultSettings = &overcoat_rightBackThighDefault,
        .altSettingsAndConditions = overcoat_rightBackThighAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_rightBackThighAlternatives)
            / sizeof(overcoat_rightBackThighAlternatives[0])
    },

    // Left thigh front collider
    {
        .collider = &overcoat_leftThighFrontCollider,
        .limbIndex = PLAYER_LIMB_LEFT_THIGH,
        .behavior = PHYS_COLLIDER_DISAPPEAR_WHEN,

        .defaultSettings = &overcoat_leftFrontThighDefault,
        .altSettingsAndConditions = overcoat_frontThighDisableConditions,
        .altSettingsAndConditionsCount = sizeof(overcoat_frontThighDisableConditions)
            / sizeof(overcoat_frontThighDisableConditions[0])
    },

    // Right thigh front collider
    {
        .collider = &overcoat_rightThighFrontCollider,
        .limbIndex = PLAYER_LIMB_RIGHT_THIGH,
        .behavior = PHYS_COLLIDER_DISAPPEAR_WHEN,

        .defaultSettings = &overcoat_rightFrontThighDefault,
        .altSettingsAndConditions = overcoat_frontThighDisableConditions,
        .altSettingsAndConditionsCount = sizeof(overcoat_frontThighDisableConditions)
            / sizeof(overcoat_frontThighDisableConditions[0])
    },

    // Left leg collider
    {
        .collider = &overcoat_leftLegCollider,
        .limbIndex = PLAYER_LIMB_LEFT_SHIN,
        .behavior = PHYS_COLLIDER_SWITCH_SETTINGS_WHEN,

        .defaultSettings = &overcoat_leftLegDefault,
        .altSettingsAndConditions = overcoat_leftLegAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_leftLegAlternatives)
            / sizeof(overcoat_leftLegAlternatives[0])
    },

    // Right leg collider
    {
        .collider = &overcoat_rightLegCollider,
        .limbIndex = PLAYER_LIMB_RIGHT_SHIN,
        .behavior = PHYS_COLLIDER_SWITCH_SETTINGS_WHEN,

        .defaultSettings = &overcoat_rightLegDefault,
        .altSettingsAndConditions = overcoat_rightLegAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_rightLegAlternatives)
            / sizeof(overcoat_rightLegAlternatives[0])
    },

    // Torso collider
    {
        .collider = &overcoat_torsoCollider,
        .limbIndex = PLAYER_LIMB_TORSO,
        .behavior = PHYS_COLLIDER_SWITCH_SETTINGS_WHEN,

        .defaultSettings = &overcoat_torsoDefault,
        .altSettingsAndConditions = overcoat_torsoAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_torsoAlternatives)
            / sizeof(overcoat_torsoAlternatives[0])
    },

    // Extra torso-area collider for rolling or forward stabbing
    {
        .collider = &overcoat_rollCollider,
        .limbIndex = PLAYER_LIMB_TORSO,
        .behavior = PHYS_COLLIDER_APPEAR_WHEN,

        .defaultSettings = NULL,
        .altSettingsAndConditions = overcoat_rollAlternatives,
        .altSettingsAndConditionsCount = sizeof(overcoat_rollAlternatives)
            / sizeof(overcoat_rollAlternatives[0])
    }
};

// Number of collider entries for overcoat
int overcoat_colliderEntryCount = sizeof(overcoat_colliderEntries)
    / sizeof(overcoat_colliderEntries[0]);


// Every capsule connection (constant and situational) that may be used.
// Connections are active only when both endpoint spheres are enabled.
static PhysSphereCollider* overcoat_potentialCapsulePairs[][2] = {
    // Across the thighs.
    { &overcoat_leftThighBackCollider,  &overcoat_rightThighBackCollider },
    { &overcoat_leftThighFrontCollider, &overcoat_rightThighFrontCollider },

    // Left thigh to left leg.
    { &overcoat_leftThighFrontCollider, &overcoat_leftLegCollider },
    { &overcoat_leftThighBackCollider,  &overcoat_leftLegCollider },

    // Right thigh to right leg.
    { &overcoat_rightThighFrontCollider, &overcoat_rightLegCollider },
    { &overcoat_rightThighBackCollider,  &overcoat_rightLegCollider },

    // Diagonal connections.
    { &overcoat_rightThighFrontCollider, &overcoat_leftLegCollider },
    { &overcoat_leftThighFrontCollider,  &overcoat_rightLegCollider },

    // Standalone spheres represented by identical capsule endpoints.
    { &overcoat_torsoCollider, &overcoat_torsoCollider },
    { &overcoat_rollCollider,  &overcoat_rollCollider }
};

// Live sphere colliders whose centers and radii are interpolated across the coat's substeps.
static PhysSphereCollider* overcoat_interpolatedSpheres[OVERCOAT_SUBSTEP_COLLIDER_COUNT] = {
    &overcoat_leftThighBackCollider,
    &overcoat_rightThighBackCollider,
    &overcoat_leftThighFrontCollider,
    &overcoat_rightThighFrontCollider,
    &overcoat_leftLegCollider,
    &overcoat_rightLegCollider,
    &overcoat_torsoCollider,
    &overcoat_rollCollider,
};


/*
=================
Rotation Limits and Reset Settings
=================
*/

static const PhysChainRotationPreset overcoat_defaultRotation = {
    OVERCOAT_RESET_ANGLE_DEFAULT, OVERCOAT_DEFAULT_ROT_LIMIT, OVERCOAT_DEFAULT_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_kamaroRotation = {
    OVERCOAT_RESET_ANGLE_KAMARO, OVERCOAT_KAMARO_UPPER_ROT_LIMIT, OVERCOAT_KAMARO_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_eponaMountEndRotation = {
    OVERCOAT_RESET_ANGLE_EPONA_MOUNT_END, OVERCOAT_EPONA_MOUNT_END_UPPER_ROT_LIMIT,
    OVERCOAT_EPONA_MOUNT_END_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_spinRotation = {
    OVERCOAT_RESET_ANGLE_DEFAULT,
    OVERCOAT_SPIN_ATTACK_UPPER_ROT_LIMIT, OVERCOAT_SPIN_ATTACK_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_fastRideRotation = {
    OVERCOAT_RESET_ANGLE_EPONA_RIDING, OVERCOAT_EPONA_UPPER_ROT_LIMIT, OVERCOAT_EPONA_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_giantMaskOffRotation = {
    OVERCOAT_RESET_ANGLE_TAKE_GIANT_MASK_OFF,
    OVERCOAT_TAKE_GIANT_MASK_OFF_UPPER_ROT_LIMIT, OVERCOAT_TAKE_GIANT_MASK_OFF_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_rollEndRotation = {
    OVERCOAT_RESET_ANGLE_ROLL_END, OVERCOAT_ROLL_END_UPPER_ROT_LIMIT, OVERCOAT_ROLL_END_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_reboundEndRotation = {
    OVERCOAT_RESET_ANGLE_REBOUND_END,
    OVERCOAT_REBOUND_END_UPPER_ROT_LIMIT,
    OVERCOAT_REBOUND_END_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_ledgeEndRotation = {
    OVERCOAT_RESET_ANGLE_CLIMB_LEDGE_END,
    OVERCOAT_CLIMB_LEDGE_END_UPPER_ROT_LIMIT, OVERCOAT_CLIMB_LEDGE_END_LOWER_ROT_LIMIT
};

static const PhysChainRotationPreset overcoat_spotlightRotation = {
    OVERCOAT_RESET_ANGLE_SPOTLIGHT, OVERCOAT_SPOTLIGHT_UPPER_ROT_LIMIT, 
    OVERCOAT_SPOTLIGHT_LOWER_ROT_LIMIT
};

static u8 Overcoat_IsFastRiding(Player* player) {
    return player->skelAnime.animation == &gPlayerAnim_link_uma_anim_fastrun;
}

static const PhysChainRotationPresetEntry overcoat_rotationEntries[] = {
    { Overcoat_IsKamaroDancing,       &overcoat_kamaroRotation },
    { Overcoat_IsSpinAttacking,       &overcoat_spinRotation },
    { Overcoat_IsSpinAttackCanceling, &overcoat_spinRotation },
    { Overcoat_IsFastRiding,          &overcoat_fastRideRotation },
    { Overcoat_IsTakingGiantMaskOff,  &overcoat_giantMaskOffRotation }
};


/*
=================
Set up Physics Object Def for Overcoat
=================
*/
// This is used as a default phys chain setting for the overcoat physics object.
static const PhysObjectDef overcoat_physDef = {
    .chains = cloth_chains,
    .chainCount = OVERCOAT_CHAIN_COUNT,
    .defaultJointPos = overcoat_defaultJointPos,
    .limbCount = OVERCOAT_BODYPART_MAX,
    .rootLimb = OVERCOAT_BODYPART_ROOT,
    .boneCount = OVERCOAT_BONE_MAX,
    .rootPosIndex = OVERCOAT_ROOT_POS,
    .rootRotIndex = OVERCOAT_ROOT_ROT,
    .baseMass = LIMB_MASS,
    .collisionRadius = OVERCOAT_LIMB_COLLIDER_RADIUS,
    .substeps = OVERCOAT_SUBSTEPS,
	.iterBudget = COLLISION_FACTOR,
	.exitSearchSteps = OVERCOAT_EXIT_SEARCH_STEPS,
	.maxYawDegrees = OVERCOAT_MAX_YAW,
    .playerAttachmentLimb = PLAYER_LIMB_TORSO,
    .rootXOffset = -16384,
    .negateRootZ = 1,
    .firstBoneRotation = PHYS_FIRST_BONE_ROTATE_FROM_PINNED,
    .gravity = GRAVITY,
    .solveOnResetFrame = 1,
    .defaultRotation = &overcoat_defaultRotation,
    .rotationEntries = overcoat_rotationEntries,
    .rotationEntryCount = sizeof(overcoat_rotationEntries) /
                          sizeof(overcoat_rotationEntries[0]),
};


// Recomp utilities
RECOMP_IMPORT("*", int recomp_printf(const char* fmt, ...));
RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char* key));


/***********************************************************************

	Overcoat Physics

***********************************************************************/

/*
=================
Set Overcoat as Custom Actor
=================
*/
// Sets profile for overcoat before registering it as actor
ActorProfile Overcoat_Profile = {
    ACTOR_ID_MAX,
    ACTORCAT_ITEMACTION,
    FLAGS,
    GAMEPLAY_KEEP,
    sizeof(Overcoat),
    Overcoat_Init,
    Overcoat_Destroy,
    Overcoat_Update,
    Overcoat_Draw,
};

s16 CUSTOM_ACTOR_OVERCOAT = ACTOR_ID_MAX;


/**
 * @brief Register overcoat as custom actor
 */
RECOMP_CALLBACK("*", recomp_on_init) void Overcoat_OnRecompInit() {
    CUSTOM_ACTOR_OVERCOAT = CustomActor_Register(&Overcoat_Profile);
}



/*
=================
Player Init
=================
*/

Overcoat* gPlayerOvercoat = NULL;
PlayState* gPlayStateOvercoat = NULL;

/**
 * @brief Create custom actor for overcoat on player_init
 * 
 * @param thisx     Actor pointer
 * @param play      Current playstate
 */
RECOMP_HOOK("Player_Init") void Overcoat_on_player_init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_outfit") && gPlayerOvercoat == NULL) {
        Actor_SpawnAsChildAndCutscene(&play->actorCtx, play, CUSTOM_ACTOR_OVERCOAT, 
                                    -367.0f, 0.0f, -245.0f, 0, 0x8000, 0, 0, 0,  0, 0);
    }
}


/**
 * @brief Initialize overcoat model and actor along with its limbs
 * 
 * This function initializes the overcoat model and its custom actor. When doing this, the function also takes
 * the standardLimbs' positions of the overcoat model (gOvercoatSkel.c) generated via Fast64. These positions 
 * are then stored into the phys limbs, which are used for Verlet Integration.
 *
 * @param thisx		Actor
 * @param play		Current playstate
 */
void Overcoat_Init(Actor* thisx, PlayState* play) {
    if (recomp_get_config_u32("change_outfit")) {
		// Initialize overcoat's states
        Player* player = GET_PLAYER(play);
        Overcoat* this = (Overcoat*)thisx;
        this->actor.room = -1;
        this->wasTransformingIntoGiant = 0;
        this->wasGiant = 0;
        this->wasKamaroDancing = 0;

        // Initialize the physics object state for overcoat.
        // Connect this overcoat's working data to its model definition.
        // The remaining members start at zero, including both readiness flags.
        this->physics = (PhysObject){
            .def = &overcoat_physDef,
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
            .interpolated = overcoat_interpolatedSpheres,
            .prevSpheres = this->prevSpheres,
            .targetSpheres = this->targetSpheres,
            .interpolatedCount = OVERCOAT_SUBSTEP_COLLIDER_COUNT,
            .connections = overcoat_sideConnections,
            .connectionCount = OVERCOAT_SIDE_CONNECTION_COUNT,
            .colliderEntries = overcoat_colliderEntries,
            .colliderEntryCount = overcoat_colliderEntryCount,
            .potentialPairs = overcoat_potentialCapsulePairs,
            .potentialPairCount = sizeof(overcoat_potentialCapsulePairs) /
                sizeof(overcoat_potentialCapsulePairs[0]),
        };

        // Connect each physics index to the limb or bone stored on this overcoat.
        PhysObject_BindLimbsAndBones(&this->physics, this->limbs, this->bones);

        // Global variable settings regarding resets or rotation limits
        Overcoat_WasTakingGiantMaskOffInPrevFrame = 0;
        Overcoat_WasKamaroDancingInPrevFrame = 0;
        Overcoat_WasMountingEponaInPrevFrame = 0;
        Overcoat_EponaMountResetFrames = 0;
        Overcoat_WasFastRidingInPrevFrame = 0;
        Overcoat_WasRollingInPrevFrame = 0;
        Overcoat_WasSwordReboundingInPrevFrame = 0;
        Overcoat_WasCoveringEyesInPrevFrame = 0;
        Overcoat_WasClimbingInPrevFrame = 0;

        this->pendingResetPreset = NULL;

        // Initialize with default reset and rotation angle limits.
        PhysObject_UpdateRotationSettings(&this->physics, player, player->transformation == PLAYER_FORM_HUMAN, 
            this->pendingResetPreset);

        // Initialize settings for every sphere collider entry.
        PhysCol_InitSphereColliderEntries(overcoat_colliderEntries, overcoat_colliderEntryCount);

        // Initialize pointer to overcoat actor and playstate.
        gPlayerOvercoat = this;
        gPlayStateOvercoat = play;

        Actor_SetScale(&this->actor, 0.01f);
        SkelAnime_InitFlex(
            play,
            &this->skelAnime,
            &gOvercoatSkel,
            NULL,
            this->jointTable,
            this->morphTable,
            GOVERCOATSKEL_NUM_LIMBS
        );

        // Verlet Integration starts here
        Verlet_InitPhysPlayer(&gOvercoatPhysPlayer, player);
        PhysObject_Init(&this->physics, &this->actor, &player->actor, this->skelAnime.jointTable, 
            player->bodyPartsPos[PLAYER_BODYPART_HEAD], gOvercoatPhysPlayer.curr_vel);

        Overcoat_InitSideConnections(this->physics.physLimbs);
    }
}


/**
 * @brief Request a coat reset when Kamaro's dance starts.
 */
RECOMP_HOOK("func_80839A10") void Overcoat_ResetOnKamaroDance(
    PlayState* play, Player* player) {
    if (player != GET_PLAYER(play) || player->transformation != PLAYER_FORM_HUMAN ||
        gPlayerOvercoat == NULL) {
        return;
    }

    // The game's function only starts the dance when grounded.
    if (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        gPlayerOvercoat->physics.needsReset = 1;
    }
}

/**
 * @brief Reset the overcoat's phys limbs' position when Jackie's door opening animation plays.
 */
RECOMP_HOOK("Player_Door_Knob") void Overcoat_ResetOnDoorOpen(PlayState* play, Player* player,
    Actor* door) {
    // Ignore this if Jackie is not in human form and overcoat is not drawn.
    if (player != GET_PLAYER(play) || player->transformation != PLAYER_FORM_HUMAN ||
        gPlayerOvercoat == NULL) {
        return;
    }

    // If Jackie is human and overcoat is being drawn, then make sure to reset overcoat shape.
    gPlayerOvercoat->physics.needsReset = 1;
}


/*
=================
Overcoat Destroy
=================
*/
/**
 * @brief Destroy overcoat model and actor
 * 
 * @param thisx     Actor pointer
 * @param play      Current playstate
 */
void Overcoat_Destroy(Actor* thisx, PlayState* play) {
    gPlayerOvercoat = NULL;
}


/*
=================
Overcoat Update
=================
*/


/**
 * @brief Select collider settings before Jackie is drawn.
 */
RECOMP_HOOK("Player_Draw") void Overcoat_on_Player_Draw(Actor* thisx, PlayState* play) {
    // Get player
    Player* player = GET_PLAYER(play);

    // If player is null, overcoat actor is null, or outfit is not set to "Cadet Jackie", then get out.
    if (thisx != &player->actor || gPlayerOvercoat == NULL || !recomp_get_config_u32("change_outfit")) {
        return;
    }

    // Select collider settings before Jackie is drawn.
    PhysCol_ApplySphereColliderEntries(overcoat_colliderEntries, overcoat_colliderEntryCount, player);
}


/**
 * @brief Get Jackie's torso limb's world position and rotation and also set up collider center world 
 * positions.
 * 
 * This function looks through Jackie's limbs. There are 5 limbs in particular that this is used for: 
 * torso, left/right thigh limbs, and left/right shin limbs. 
 * 
 * The torso limb's world position and rotation values are extracted for assigning the overcoat actor's
 * position and rotation to the world. The overcoat's directional axes relative to the world are also 
 * captured for setting rotation limits to the phys limbs of the overcoat.
 * 
 * The other limbs are observed to assign respective colliders for the overcoat.
 */
RECOMP_HOOK("Player_PostLimbDrawGameplay") void Overcoat_on_Player_PostLimbDrawGameplay(
    PlayState* play, s32 limbIndex, Gfx** dList1, Gfx** dList2, Vec3s* rot, Actor* actor) {
    // Get player
    Player* player = GET_PLAYER(play);

    // If player is null, overcoat is null, or outfit is not set to "Cadet Jackie", then get out.
    if (actor != &player->actor || gPlayerOvercoat == NULL || !recomp_get_config_u32("change_outfit")) {
        return;
    }

    // Attach the overcoat to the limb specified in physdef (torso limb here) and perform its physics
    PhysObject_OnPlayerLimbDraw(&gPlayerOvercoat->physics, limbIndex);
}


/**
 * @brief Update draw state of overcoat based on current state of player
 * 
 * This function updates the draw state of the overcoat based on the player's current state. In other 
 * words, it assigns a variable (hideInFirstPerson) indicating whether the overcoat should be drawn or 
 * not based on the following states:
 * 
 * 1. C-Up First Person View:
 * 
 *      - If the camera is in first person mode AND is less than a specific distance away from the player's 
 *        head, then hide the overcoat
 * 
 * 2. Bow/Hookshot First Person View
 * 
 *      - If the player is in first person view with bow or hookshot And the camera is less than a specific
 *        distance away from the player's head, then hide the overcoat
 * 
 * 3. Transformed into non-human
 *      - If the player transforms into a non-human form (Deku, Goron, Zora, FD), then hide the overcoat
 * 
 * @param thisx Overcoat actor
 * @param play  Current playstate
 */
void Overcoat_Update(Actor* thisx, PlayState* play) {
    Player* player = GET_PLAYER(play);
    Overcoat* this = (Overcoat*)thisx;

    /********************************
     Request reset after target animations end
    ********************************/

    // Request reset for after roll animation ends.
    u8 currRolling = Overcoat_IsRolling(player);

    if (Overcoat_WasRollingInPrevFrame && !currRolling) {
        this->pendingResetPreset = &overcoat_rollEndRotation;
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    Overcoat_WasRollingInPrevFrame = currRolling;   // Save current roll anim state to prev frame

    // Request the ledge-climb reset once when climbing stops.
    u8 currClimbingFromLedge = Overcoat_IsClimbingFromLedge(player);
    
    if (Overcoat_WasClimbingInPrevFrame && !currClimbingFromLedge) {
        this->pendingResetPreset = &overcoat_ledgeEndRotation;
        this->physics.needsReset = PHYS_RESET_SOFT;
    }
    
    Overcoat_WasClimbingInPrevFrame = currClimbingFromLedge; // Save current climb anim state to prev frame

    /********************************
     Kamaro Dance Start Reset
    ********************************/
    // Reset when Kamaro Dance animation starts.
    // This is determined by if anim wasn't being played in the previous frame but is being played now.
    if (!Overcoat_WasKamaroDancingInPrevFrame && Overcoat_IsKamaroDancing(player)) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    Overcoat_WasKamaroDancingInPrevFrame = Overcoat_IsKamaroDancing(player);

    /********************************
     Kamaro Dance End Reset
    ********************************/
    // Restore the default reset shape when the dance ends.
    if (this->wasKamaroDancing && !Overcoat_IsKamaroDancing(player)) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    this->wasKamaroDancing = Overcoat_IsKamaroDancing(player);

    /********************************
     Reset when Jackie finishes mounting Epona
    ********************************/
    u8 currMountingEpona = Overcoat_IsMountingEpona(player);

    // The player switches directly from either mount animation to the seated wait animation.
    if (Overcoat_WasMountingEponaInPrevFrame && !currMountingEpona &&
        (player->stateFlags1 & PLAYER_STATE1_800000)) {
        Overcoat_EponaMountResetFrames = 2;
    }

    if (Overcoat_EponaMountResetFrames > 0) {
        this->pendingResetPreset = &overcoat_eponaMountEndRotation;
        this->physics.needsReset = PHYS_RESET_HARD;
        Overcoat_EponaMountResetFrames--;
    }

    Overcoat_WasMountingEponaInPrevFrame = currMountingEpona;

    /********************************
     Epona Fast Ride Start Reset
    ********************************/
    // Reset when fast ride animation is enabled.
    // This is determined by if anim wasn't being played in the previous frame but is being played now.
    if (!Overcoat_WasFastRidingInPrevFrame && 
        (player->skelAnime.animation == &gPlayerAnim_link_uma_anim_fastrun)) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    Overcoat_WasFastRidingInPrevFrame = 
        (player->skelAnime.animation == &gPlayerAnim_link_uma_anim_fastrun);

    /********************************
     Rebound after Hitting Boulder Reset
    ********************************/
    // Reset right after hitting boulder with 2H sword (Great Fairy Sword).
    u8 currSwordRebounding = Overcoat_IsSwordRebounding(player);

    if (Overcoat_WasSwordReboundingInPrevFrame && !currSwordRebounding) {
        this->pendingResetPreset = &overcoat_reboundEndRotation;
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    Overcoat_WasSwordReboundingInPrevFrame = currSwordRebounding;

    /********************************
     Covering Eyes Reset
    ********************************/
    // Reset right after Jackie covers her eyes from Garo Master SD or spotlight.
    u8 currCoveringEyes = Overcoat_IsCoveringEyes(player);

    if (Overcoat_WasCoveringEyesInPrevFrame != currCoveringEyes) {
        this->pendingResetPreset = &overcoat_spotlightRotation;
        this->physics.needsReset = 1;
    }

    Overcoat_WasCoveringEyesInPrevFrame = currCoveringEyes;

    /********************************
     Giant's Mask Mask Off Start Reset
    ********************************/
    // Reset when Jackie takes the Giant's Mask off.
    // This is determined by if anim wasn't being played in the previous frame but is being played now.
    if (!Overcoat_WasTakingGiantMaskOffInPrevFrame && Overcoat_IsTakingGiantMaskOff(player)) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    Overcoat_WasTakingGiantMaskOffInPrevFrame = Overcoat_IsTakingGiantMaskOff(player);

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
        this->physics.needsReset = PHYS_RESET_SOFT;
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
    // Get reset positions of overcoats' phys limbs when transforming from non-human to human
    if (player->transformation != PLAYER_FORM_HUMAN) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    /********************************
     First-Person Camera
    ********************************/
    // Keep a reset pending while Jackie is in first person.
    if (Overcoat_IsInFirstPerson(play, player)) {
        this->physics.needsReset = PHYS_RESET_SOFT;
    }

    /********************************
     Transformation into Non-Human
    ********************************/
    // Remove overcoat when player transforms from human to non-human
    if (player->transformation != PLAYER_FORM_HUMAN && gPlayerOvercoat != NULL &&
        player->actor.draw == NULL) {
        Actor_Kill(&this->actor);
        gPlayerOvercoat = NULL;
        return;
    }


    /********************************
     Apply Reset and Rotation Limits
    ********************************/
    PhysObject_UpdateRotationSettings(&this->physics, player, player->transformation == PLAYER_FORM_HUMAN,
        this->pendingResetPreset);
}


/*
=================
Overcoat Draw
=================
*/

/**
 * @brief Update the overcoat physics and draw its skeleton after the player finishes drawing.
 *
 * The player's limb draw hooks capture the torso pose and collider positions used by the overcoat. This hook 
 * runs when Player_Draw returns, so the physics update can use the attachment and collider data from the 
 * current draw.
 *
 * On an eligible, unpaused draw, calculate the net force from Jackie's movement and gravity.
 * PhysObject_UpdateBodyPartsPos then handles any requested reset, positions the root and pinned limbs from the 
 * torso pose, prepares the active colliders, and solves the coat chains. If the chains were rebuilt and solved, 
 * clear the pending animation-end reset preset. A skipped update leaves the preset available for the next 
 * rebuild attempt.
 *
 * Once the simulation history is ready, rotate the overcoat's skeleton joints from the simulated bone positions 
 * and draw the model. While paused, draw the last pose without advancing the simulation. First-person bow or 
 * hookshot use hides the coat and requests a reset for the next eligible physics update.
 */
RECOMP_HOOK_RETURN ("Player_Draw") void main_Draw_Overcoat_with_Physics(void) {
    // Only draw when mod's config indicates that cadet outfit model needs to be drawn instead of 'default'
    if (!recomp_get_config_u32("change_outfit") || gPlayerOvercoat == NULL || gPlayStateOvercoat == NULL) {
        return;
    }
    
    Player* player = GET_PLAYER(gPlayStateOvercoat);
    PlayState* play = gPlayStateOvercoat;

    // Only draw when human and not transforming into non-human form
    if (recomp_get_config_u32("change_outfit") && gPlayerOvercoat != NULL && 
    player->transformation == PLAYER_FORM_HUMAN && player->actor.draw != NULL && 
    !(player->stateFlags2 & PLAYER_STATE2_20000000)) {
        Overcoat* this = gPlayerOvercoat;

        // Don't draw overcoat while in first person view with bow or hookshot
        if (Overcoat_IsInFirstPerson(play, player)) {
            this->physics.needsReset = 1;
            return;
        }

        // Update overcoat physics only when game is not paused or in transition state into pause menu
        if (play->pauseCtx.state == 0) {
            // Prepare colliders for this frame.
            PhysSphereCollider* activePairs[OVERCOAT_CAPSULE_CAPACITY][2];

            // Update the physics limbs and rotate the actual overcoat actor's skeleton joints based on physics.
            PhysObjectFrameResult frameResult = PhysObject_UpdatePose(&this->physics, &this->actor, player, 
                &gOvercoatPhysPlayer, this->skelAnime.jointTable, activePairs);

            if (frameResult == PHYS_OBJECT_FRAME_SKIPPED) {
                return;
            }

            // The coat successfully rebuilt its chains using the selected preset.
            if (frameResult == PHYS_OBJECT_FRAME_RESET_AND_SOLVED) {
                this->pendingResetPreset = NULL;
            }
        }

        // Draw overcoat with all the physics-based rotations and with visual game states (e.g. blinking effect)
        CustomPlayerActor_DrawFlexOpa(play, player, &this->actor, &this->skelAnime);
    }
}


/**
 * @brief Function unused; use main_Draw_Overcoat_with_Physics() instead.
 * 
 * All drawing functionality has been moved to main_Draw_Overcoat_with_Physics() due to this function not 
 * firing during the Song of Time, Inverted Song of Time, Double Song of Time cutscenes.
 * 
 * In other words, the overcoat model does not get drawn for the frame during these cutscenes, removing 
 * them from the game during the cutscene.
 */
void Overcoat_Draw(Actor* thisx, PlayState* play) {

}