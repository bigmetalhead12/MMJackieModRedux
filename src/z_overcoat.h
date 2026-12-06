/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

========================================================================
*/

#ifndef Z_OVERCOAT_H
#define Z_OVERCOAT_H

#include "ultra64.h"
#include "global.h"
#include "gOvercoatSkel.h"
#include "verlet_physics.h"
#include "physics_collision.h"
#include "physics_chain.h"
#include "physics_simulation.h"
#include "physics_object.h"


/***********************************************************************

	Macros

***********************************************************************/

#define OVERCOAT_CHAIN_COUNT 21             // Number of phys chain(s) associated with overcoat actor
#define OVERCOAT_CAPSULE_CAPACITY 10        // Max # of capsule colliders
#define OVERCOAT_SUBSTEP_COLLIDER_COUNT 8


/***********************************************************************

	Overcoat Physics

***********************************************************************/
// Set up physics object that carries velocity and rotation of overcoat actor
PhysPlayer gOvercoatPhysPlayer;

// StandardLimb of overcoat's model generated through Fast 64 (from gOvercoatSkel)
extern StandardLimb gOvercoatSkelLimb_000;      // Root
extern StandardLimb gOvercoatSkelLimb_001;
extern StandardLimb gOvercoatSkelLimb_002;
extern StandardLimb gOvercoatSkelLimb_003;
extern StandardLimb gOvercoatSkelLimb_004;
extern StandardLimb gOvercoatSkelLimb_005;
extern StandardLimb gOvercoatSkelLimb_006;
extern StandardLimb gOvercoatSkelLimb_007;
extern StandardLimb gOvercoatSkelLimb_008;
extern StandardLimb gOvercoatSkelLimb_009;
extern StandardLimb gOvercoatSkelLimb_010;
extern StandardLimb gOvercoatSkelLimb_011;
extern StandardLimb gOvercoatSkelLimb_012;
extern StandardLimb gOvercoatSkelLimb_013;
extern StandardLimb gOvercoatSkelLimb_014;
extern StandardLimb gOvercoatSkelLimb_015;
extern StandardLimb gOvercoatSkelLimb_016;
extern StandardLimb gOvercoatSkelLimb_017;
extern StandardLimb gOvercoatSkelLimb_018;
extern StandardLimb gOvercoatSkelLimb_019;
extern StandardLimb gOvercoatSkelLimb_020;
extern StandardLimb gOvercoatSkelLimb_021;
extern StandardLimb gOvercoatSkelLimb_022;
extern StandardLimb gOvercoatSkelLimb_023;
extern StandardLimb gOvercoatSkelLimb_024;
extern StandardLimb gOvercoatSkelLimb_025;
extern StandardLimb gOvercoatSkelLimb_026;
extern StandardLimb gOvercoatSkelLimb_027;
extern StandardLimb gOvercoatSkelLimb_028;
extern StandardLimb gOvercoatSkelLimb_029;
extern StandardLimb gOvercoatSkelLimb_030;
extern StandardLimb gOvercoatSkelLimb_031;
extern StandardLimb gOvercoatSkelLimb_032;
extern StandardLimb gOvercoatSkelLimb_033;
extern StandardLimb gOvercoatSkelLimb_034;
extern StandardLimb gOvercoatSkelLimb_035;
extern StandardLimb gOvercoatSkelLimb_036;
extern StandardLimb gOvercoatSkelLimb_037;
extern StandardLimb gOvercoatSkelLimb_038;
extern StandardLimb gOvercoatSkelLimb_039;
extern StandardLimb gOvercoatSkelLimb_040;
extern StandardLimb gOvercoatSkelLimb_041;
extern StandardLimb gOvercoatSkelLimb_042;
extern StandardLimb gOvercoatSkelLimb_043;
extern StandardLimb gOvercoatSkelLimb_044;
extern StandardLimb gOvercoatSkelLimb_045;
extern StandardLimb gOvercoatSkelLimb_046;
extern StandardLimb gOvercoatSkelLimb_047;
extern StandardLimb gOvercoatSkelLimb_048;
extern StandardLimb gOvercoatSkelLimb_049;
extern StandardLimb gOvercoatSkelLimb_050;
extern StandardLimb gOvercoatSkelLimb_051;
extern StandardLimb gOvercoatSkelLimb_052;
extern StandardLimb gOvercoatSkelLimb_053;
extern StandardLimb gOvercoatSkelLimb_054;
extern StandardLimb gOvercoatSkelLimb_055;
extern StandardLimb gOvercoatSkelLimb_056;
extern StandardLimb gOvercoatSkelLimb_057;
extern StandardLimb gOvercoatSkelLimb_058;
extern StandardLimb gOvercoatSkelLimb_059;
extern StandardLimb gOvercoatSkelLimb_060;
extern StandardLimb gOvercoatSkelLimb_061;
extern StandardLimb gOvercoatSkelLimb_062;
extern StandardLimb gOvercoatSkelLimb_063;
extern StandardLimb gOvercoatSkelLimb_064;
extern StandardLimb gOvercoatSkelLimb_065;
extern StandardLimb gOvercoatSkelLimb_066;
extern StandardLimb gOvercoatSkelLimb_067;
extern StandardLimb gOvercoatSkelLimb_068;
extern StandardLimb gOvercoatSkelLimb_069;
extern StandardLimb gOvercoatSkelLimb_070;
extern StandardLimb gOvercoatSkelLimb_071;
extern StandardLimb gOvercoatSkelLimb_072;
extern StandardLimb gOvercoatSkelLimb_073;
extern StandardLimb gOvercoatSkelLimb_074;
extern StandardLimb gOvercoatSkelLimb_075;
extern StandardLimb gOvercoatSkelLimb_076;
extern StandardLimb gOvercoatSkelLimb_077;
extern StandardLimb gOvercoatSkelLimb_078;
extern StandardLimb gOvercoatSkelLimb_079;
extern StandardLimb gOvercoatSkelLimb_080;
extern StandardLimb gOvercoatSkelLimb_081;
extern StandardLimb gOvercoatSkelLimb_082;
extern StandardLimb gOvercoatSkelLimb_083;
extern StandardLimb gOvercoatSkelLimb_084;
extern StandardLimb gOvercoatSkelLimb_085;
extern StandardLimb gOvercoatSkelLimb_086;
extern StandardLimb gOvercoatSkelLimb_087;
extern StandardLimb gOvercoatSkelLimb_088;
extern StandardLimb gOvercoatSkelLimb_089;
extern StandardLimb gOvercoatSkelLimb_090;
extern StandardLimb gOvercoatSkelLimb_091;
extern StandardLimb gOvercoatSkelLimb_092;
extern StandardLimb gOvercoatSkelLimb_093;
extern StandardLimb gOvercoatSkelLimb_094;
extern StandardLimb gOvercoatSkelLimb_095;
extern StandardLimb gOvercoatSkelLimb_096;
extern StandardLimb gOvercoatSkelLimb_097;
extern StandardLimb gOvercoatSkelLimb_098;
extern StandardLimb gOvercoatSkelLimb_099;
extern StandardLimb gOvercoatSkelLimb_100;
extern StandardLimb gOvercoatSkelLimb_101;
extern StandardLimb gOvercoatSkelLimb_102;
extern StandardLimb gOvercoatSkelLimb_103;
extern StandardLimb gOvercoatSkelLimb_104;
extern StandardLimb gOvercoatSkelLimb_105;
extern StandardLimb gOvercoatSkelLimb_106;
extern StandardLimb gOvercoatSkelLimb_107;
extern StandardLimb gOvercoatSkelLimb_108;
extern StandardLimb gOvercoatSkelLimb_109;
extern StandardLimb gOvercoatSkelLimb_110;
extern StandardLimb gOvercoatSkelLimb_111;
extern StandardLimb gOvercoatSkelLimb_112;
extern StandardLimb gOvercoatSkelLimb_113;
extern StandardLimb gOvercoatSkelLimb_114;
extern StandardLimb gOvercoatSkelLimb_115;
extern StandardLimb gOvercoatSkelLimb_116;
extern StandardLimb gOvercoatSkelLimb_117;
extern StandardLimb gOvercoatSkelLimb_118;
extern StandardLimb gOvercoatSkelLimb_119;
extern StandardLimb gOvercoatSkelLimb_120;
extern StandardLimb gOvercoatSkelLimb_121;
extern StandardLimb gOvercoatSkelLimb_122;
extern StandardLimb gOvercoatSkelLimb_123;
extern StandardLimb gOvercoatSkelLimb_124;
extern StandardLimb gOvercoatSkelLimb_125;
extern StandardLimb gOvercoatSkelLimb_126;
extern StandardLimb gOvercoatSkelLimb_127;
extern StandardLimb gOvercoatSkelLimb_128;
extern StandardLimb gOvercoatSkelLimb_129;
extern StandardLimb gOvercoatSkelLimb_130;
extern StandardLimb gOvercoatSkelLimb_131;
extern StandardLimb gOvercoatSkelLimb_132;
extern StandardLimb gOvercoatSkelLimb_133;
extern StandardLimb gOvercoatSkelLimb_134;
extern StandardLimb gOvercoatSkelLimb_135;
extern StandardLimb gOvercoatSkelLimb_136;
extern StandardLimb gOvercoatSkelLimb_137;
extern StandardLimb gOvercoatSkelLimb_138;
extern StandardLimb gOvercoatSkelLimb_139;
extern StandardLimb gOvercoatSkelLimb_140;
extern StandardLimb gOvercoatSkelLimb_141;
extern StandardLimb gOvercoatSkelLimb_142;
extern StandardLimb gOvercoatSkelLimb_143;
extern StandardLimb gOvercoatSkelLimb_144;
extern StandardLimb gOvercoatSkelLimb_145;
extern StandardLimb gOvercoatSkelLimb_146;
extern StandardLimb gOvercoatSkelLimb_147;
extern StandardLimb gOvercoatSkelLimb_148;
extern StandardLimb gOvercoatSkelLimb_149;
extern StandardLimb gOvercoatSkelLimb_150;
extern StandardLimb gOvercoatSkelLimb_151;
extern StandardLimb gOvercoatSkelLimb_152;
extern StandardLimb gOvercoatSkelLimb_153;
extern StandardLimb gOvercoatSkelLimb_154;
extern StandardLimb gOvercoatSkelLimb_155;
extern StandardLimb gOvercoatSkelLimb_156;
extern StandardLimb gOvercoatSkelLimb_157;
extern StandardLimb gOvercoatSkelLimb_158;
extern StandardLimb gOvercoatSkelLimb_159;
extern StandardLimb gOvercoatSkelLimb_160;
extern StandardLimb gOvercoatSkelLimb_161;
extern StandardLimb gOvercoatSkelLimb_162;
extern StandardLimb gOvercoatSkelLimb_163;
extern StandardLimb gOvercoatSkelLimb_164;
extern StandardLimb gOvercoatSkelLimb_165;
extern StandardLimb gOvercoatSkelLimb_166;
extern StandardLimb gOvercoatSkelLimb_167;
extern StandardLimb gOvercoatSkelLimb_168;
extern StandardLimb gOvercoatSkelLimb_169;
extern StandardLimb gOvercoatSkelLimb_170;
extern StandardLimb gOvercoatSkelLimb_171;
extern StandardLimb gOvercoatSkelLimb_172;
extern StandardLimb gOvercoatSkelLimb_173;
extern StandardLimb gOvercoatSkelLimb_174;
extern StandardLimb gOvercoatSkelLimb_175;
extern StandardLimb gOvercoatSkelLimb_176;
extern StandardLimb gOvercoatSkelLimb_177;
extern StandardLimb gOvercoatSkelLimb_178;
extern StandardLimb gOvercoatSkelLimb_179;
extern StandardLimb gOvercoatSkelLimb_180;
extern StandardLimb gOvercoatSkelLimb_181;
extern StandardLimb gOvercoatSkelLimb_182;
extern StandardLimb gOvercoatSkelLimb_183;
extern StandardLimb gOvercoatSkelLimb_184;
extern StandardLimb gOvercoatSkelLimb_185;
extern StandardLimb gOvercoatSkelLimb_186;
extern StandardLimb gOvercoatSkelLimb_187;
extern StandardLimb gOvercoatSkelLimb_188;
extern StandardLimb gOvercoatSkelLimb_189;
extern StandardLimb gOvercoatSkelLimb_190;
extern StandardLimb gOvercoatSkelLimb_191;
extern StandardLimb gOvercoatSkelLimb_192;
extern StandardLimb gOvercoatSkelLimb_193;
extern StandardLimb gOvercoatSkelLimb_194;
extern StandardLimb gOvercoatSkelLimb_195;

// Enum for indicating overcoat's skeleton limbs
typedef enum OvercoatBodyPart {
    OVERCOAT_BODYPART_ROOT,     // Root
    OVERCOAT_BODYPART_BACKLIMB_A,        // Back limb A
    OVERCOAT_BODYPART_BACKLIMB_B,
    OVERCOAT_BODYPART_BACKLIMB_C,
    OVERCOAT_BODYPART_BACKLIMB_D,
    OVERCOAT_BODYPART_BACKLIMB_E,
    OVERCOAT_BODYPART_BACKLIMB_F,
    OVERCOAT_BODYPART_BACKLIMB_G,
    OVERCOAT_BODYPART_BACKLIMB_H,
    OVERCOAT_BODYPART_BACKLIMB_I,
    OVERCOAT_BODYPART_LEFTLIMB0_A,      // Left Limb 0 A
    OVERCOAT_BODYPART_LEFTLIMB0_B,
    OVERCOAT_BODYPART_LEFTLIMB0_C,
    OVERCOAT_BODYPART_LEFTLIMB0_D,
    OVERCOAT_BODYPART_LEFTLIMB0_E,
    OVERCOAT_BODYPART_LEFTLIMB0_F,
    OVERCOAT_BODYPART_LEFTLIMB0_G,
    OVERCOAT_BODYPART_LEFTLIMB0_H,
    OVERCOAT_BODYPART_LEFTLIMB0_I,
    OVERCOAT_BODYPART_LEFTLIMB1_A,      // Left Limb 1 A
    OVERCOAT_BODYPART_LEFTLIMB1_B,
    OVERCOAT_BODYPART_LEFTLIMB1_C,
    OVERCOAT_BODYPART_LEFTLIMB1_D,
    OVERCOAT_BODYPART_LEFTLIMB1_E,
    OVERCOAT_BODYPART_LEFTLIMB1_F,
    OVERCOAT_BODYPART_LEFTLIMB1_G,
    OVERCOAT_BODYPART_LEFTLIMB1_H,
    OVERCOAT_BODYPART_LEFTLIMB1_I,
    OVERCOAT_BODYPART_LEFTLIMB2_A,      // Left Limb 2 A
    OVERCOAT_BODYPART_LEFTLIMB2_B,
    OVERCOAT_BODYPART_LEFTLIMB2_C,
    OVERCOAT_BODYPART_LEFTLIMB2_D,
    OVERCOAT_BODYPART_LEFTLIMB2_E,
    OVERCOAT_BODYPART_LEFTLIMB2_F,
    OVERCOAT_BODYPART_LEFTLIMB2_G,
    OVERCOAT_BODYPART_LEFTLIMB2_H,
    OVERCOAT_BODYPART_LEFTLIMB2_I,
    OVERCOAT_BODYPART_LEFTLIMB3_A,      // Left Limb 3 A
    OVERCOAT_BODYPART_LEFTLIMB3_B,
    OVERCOAT_BODYPART_LEFTLIMB3_C,
    OVERCOAT_BODYPART_LEFTLIMB3_D,
    OVERCOAT_BODYPART_LEFTLIMB3_E,
    OVERCOAT_BODYPART_LEFTLIMB3_F,
    OVERCOAT_BODYPART_LEFTLIMB3_G,
    OVERCOAT_BODYPART_LEFTLIMB3_H,
    OVERCOAT_BODYPART_LEFTLIMB3_I,
    OVERCOAT_BODYPART_LEFTLIMB4_A,      // Left Limb 4 A
    OVERCOAT_BODYPART_LEFTLIMB4_B,
    OVERCOAT_BODYPART_LEFTLIMB4_C,
    OVERCOAT_BODYPART_LEFTLIMB4_D,
    OVERCOAT_BODYPART_LEFTLIMB4_E,
    OVERCOAT_BODYPART_LEFTLIMB4_F,
    OVERCOAT_BODYPART_LEFTLIMB4_G,
    OVERCOAT_BODYPART_LEFTLIMB4_H,
    OVERCOAT_BODYPART_LEFTLIMB4_I,
    OVERCOAT_BODYPART_LEFTLIMB5_A,      // Left Limb 5 A
    OVERCOAT_BODYPART_LEFTLIMB5_B,
    OVERCOAT_BODYPART_LEFTLIMB5_C,
    OVERCOAT_BODYPART_LEFTLIMB5_D,
    OVERCOAT_BODYPART_LEFTLIMB5_E,
    OVERCOAT_BODYPART_LEFTLIMB5_F,
    OVERCOAT_BODYPART_LEFTLIMB5_G,
    OVERCOAT_BODYPART_LEFTLIMB5_H,
    OVERCOAT_BODYPART_LEFTLIMB5_I,
    OVERCOAT_BODYPART_LEFTLIMB5_J,
    OVERCOAT_BODYPART_LEFTLIMB5_K,
    OVERCOAT_BODYPART_LEFTLIMB5_L,
    OVERCOAT_BODYPART_LEFTLIMB6_A,      // Left Limb 6 A
    OVERCOAT_BODYPART_LEFTLIMB6_B,
    OVERCOAT_BODYPART_LEFTLIMB6_C,
    OVERCOAT_BODYPART_LEFTLIMB6_D,
    OVERCOAT_BODYPART_LEFTLIMB6_E,
    OVERCOAT_BODYPART_LEFTLIMB6_F,
    OVERCOAT_BODYPART_LEFTLIMB6_G,
    OVERCOAT_BODYPART_LEFTLIMB6_H,
    OVERCOAT_BODYPART_LEFTLIMB6_I,
    OVERCOAT_BODYPART_LEFTLIMB7_A,      // Left Limb 7 A
    OVERCOAT_BODYPART_LEFTLIMB7_B,
    OVERCOAT_BODYPART_LEFTLIMB7_C,
    OVERCOAT_BODYPART_LEFTLIMB7_D,
    OVERCOAT_BODYPART_LEFTLIMB7_E,
    OVERCOAT_BODYPART_LEFTLIMB7_F,
    OVERCOAT_BODYPART_LEFTLIMB7_G,
    OVERCOAT_BODYPART_LEFTLIMB7_H,
    OVERCOAT_BODYPART_LEFTLIMB7_I,
    OVERCOAT_BODYPART_LEFTLIMB8_A,      // Left Limb 8 A
    OVERCOAT_BODYPART_LEFTLIMB8_B,
    OVERCOAT_BODYPART_LEFTLIMB8_C,
    OVERCOAT_BODYPART_LEFTLIMB8_D,
    OVERCOAT_BODYPART_LEFTLIMB8_E,
    OVERCOAT_BODYPART_LEFTLIMB8_F,
    OVERCOAT_BODYPART_LEFTLIMB8_G,
    OVERCOAT_BODYPART_LEFTLIMB8_H,
    OVERCOAT_BODYPART_LEFTLIMB8_I,
    OVERCOAT_BODYPART_LEFTLIMB9_A,      // Left Limb 9 A
    OVERCOAT_BODYPART_LEFTLIMB9_B,
    OVERCOAT_BODYPART_LEFTLIMB9_C,
    OVERCOAT_BODYPART_LEFTLIMB9_D,
    OVERCOAT_BODYPART_LEFTLIMB9_E,
    OVERCOAT_BODYPART_LEFTLIMB9_F,
    OVERCOAT_BODYPART_LEFTLIMB9_G,
    OVERCOAT_BODYPART_LEFTLIMB9_H,
    OVERCOAT_BODYPART_LEFTLIMB9_I,
    OVERCOAT_BODYPART_RIGHTLIMB0_A,      // Right Limb 0 A
    OVERCOAT_BODYPART_RIGHTLIMB0_B,
    OVERCOAT_BODYPART_RIGHTLIMB0_C,
    OVERCOAT_BODYPART_RIGHTLIMB0_D,
    OVERCOAT_BODYPART_RIGHTLIMB0_E,
    OVERCOAT_BODYPART_RIGHTLIMB0_F,
    OVERCOAT_BODYPART_RIGHTLIMB0_G,
    OVERCOAT_BODYPART_RIGHTLIMB0_H,
    OVERCOAT_BODYPART_RIGHTLIMB0_I,
    OVERCOAT_BODYPART_RIGHTLIMB1_A,      // Right Limb 1 A
    OVERCOAT_BODYPART_RIGHTLIMB1_B,
    OVERCOAT_BODYPART_RIGHTLIMB1_C,
    OVERCOAT_BODYPART_RIGHTLIMB1_D,
    OVERCOAT_BODYPART_RIGHTLIMB1_E,
    OVERCOAT_BODYPART_RIGHTLIMB1_F,
    OVERCOAT_BODYPART_RIGHTLIMB1_G,
    OVERCOAT_BODYPART_RIGHTLIMB1_H,
    OVERCOAT_BODYPART_RIGHTLIMB1_I,
    OVERCOAT_BODYPART_RIGHTLIMB2_A,      // Right Limb 2 A
    OVERCOAT_BODYPART_RIGHTLIMB2_B,
    OVERCOAT_BODYPART_RIGHTLIMB2_C,
    OVERCOAT_BODYPART_RIGHTLIMB2_D,
    OVERCOAT_BODYPART_RIGHTLIMB2_E,
    OVERCOAT_BODYPART_RIGHTLIMB2_F,
    OVERCOAT_BODYPART_RIGHTLIMB2_G,
    OVERCOAT_BODYPART_RIGHTLIMB2_H,
    OVERCOAT_BODYPART_RIGHTLIMB2_I,
    OVERCOAT_BODYPART_RIGHTLIMB3_A,      // Right Limb 3 A
    OVERCOAT_BODYPART_RIGHTLIMB3_B,
    OVERCOAT_BODYPART_RIGHTLIMB3_C,
    OVERCOAT_BODYPART_RIGHTLIMB3_D,
    OVERCOAT_BODYPART_RIGHTLIMB3_E,
    OVERCOAT_BODYPART_RIGHTLIMB3_F,
    OVERCOAT_BODYPART_RIGHTLIMB3_G,
    OVERCOAT_BODYPART_RIGHTLIMB3_H,
    OVERCOAT_BODYPART_RIGHTLIMB3_I,
    OVERCOAT_BODYPART_RIGHTLIMB4_A,      // Right Limb 4 A
    OVERCOAT_BODYPART_RIGHTLIMB4_B,
    OVERCOAT_BODYPART_RIGHTLIMB4_C,
    OVERCOAT_BODYPART_RIGHTLIMB4_D,
    OVERCOAT_BODYPART_RIGHTLIMB4_E,
    OVERCOAT_BODYPART_RIGHTLIMB4_F,
    OVERCOAT_BODYPART_RIGHTLIMB4_G,
    OVERCOAT_BODYPART_RIGHTLIMB4_H,
    OVERCOAT_BODYPART_RIGHTLIMB4_I,
    OVERCOAT_BODYPART_RIGHTLIMB5_A,      // Right Limb 5 A
    OVERCOAT_BODYPART_RIGHTLIMB5_B,
    OVERCOAT_BODYPART_RIGHTLIMB5_C,
    OVERCOAT_BODYPART_RIGHTLIMB5_D,
    OVERCOAT_BODYPART_RIGHTLIMB5_E,
    OVERCOAT_BODYPART_RIGHTLIMB5_F,
    OVERCOAT_BODYPART_RIGHTLIMB5_G,
    OVERCOAT_BODYPART_RIGHTLIMB5_H,
    OVERCOAT_BODYPART_RIGHTLIMB5_I,
    OVERCOAT_BODYPART_RIGHTLIMB5_J,
    OVERCOAT_BODYPART_RIGHTLIMB5_K,
    OVERCOAT_BODYPART_RIGHTLIMB5_L,
    OVERCOAT_BODYPART_RIGHTLIMB6_A,      // Right Limb 6 A
    OVERCOAT_BODYPART_RIGHTLIMB6_B,
    OVERCOAT_BODYPART_RIGHTLIMB6_C,
    OVERCOAT_BODYPART_RIGHTLIMB6_D,
    OVERCOAT_BODYPART_RIGHTLIMB6_E,
    OVERCOAT_BODYPART_RIGHTLIMB6_F,
    OVERCOAT_BODYPART_RIGHTLIMB6_G,
    OVERCOAT_BODYPART_RIGHTLIMB6_H,
    OVERCOAT_BODYPART_RIGHTLIMB6_I,
    OVERCOAT_BODYPART_RIGHTLIMB7_A,      // Right Limb 7 A
    OVERCOAT_BODYPART_RIGHTLIMB7_B,
    OVERCOAT_BODYPART_RIGHTLIMB7_C,
    OVERCOAT_BODYPART_RIGHTLIMB7_D,
    OVERCOAT_BODYPART_RIGHTLIMB7_E,
    OVERCOAT_BODYPART_RIGHTLIMB7_F,
    OVERCOAT_BODYPART_RIGHTLIMB7_G,
    OVERCOAT_BODYPART_RIGHTLIMB7_H,
    OVERCOAT_BODYPART_RIGHTLIMB7_I,
    OVERCOAT_BODYPART_RIGHTLIMB8_A,      // Right Limb 8 A
    OVERCOAT_BODYPART_RIGHTLIMB8_B,
    OVERCOAT_BODYPART_RIGHTLIMB8_C,
    OVERCOAT_BODYPART_RIGHTLIMB8_D,
    OVERCOAT_BODYPART_RIGHTLIMB8_E,
    OVERCOAT_BODYPART_RIGHTLIMB8_F,
    OVERCOAT_BODYPART_RIGHTLIMB8_G,
    OVERCOAT_BODYPART_RIGHTLIMB8_H,
    OVERCOAT_BODYPART_RIGHTLIMB8_I,
    OVERCOAT_BODYPART_RIGHTLIMB9_A,      // Right Limb 9 A
    OVERCOAT_BODYPART_RIGHTLIMB9_B,
    OVERCOAT_BODYPART_RIGHTLIMB9_C,
    OVERCOAT_BODYPART_RIGHTLIMB9_D,
    OVERCOAT_BODYPART_RIGHTLIMB9_E,
    OVERCOAT_BODYPART_RIGHTLIMB9_F,
    OVERCOAT_BODYPART_RIGHTLIMB9_G,
    OVERCOAT_BODYPART_RIGHTLIMB9_H,
    OVERCOAT_BODYPART_RIGHTLIMB9_I,
    OVERCOAT_BODYPART_MAX
} OvercoatBodyPart;

// Enum for indicating overcoat's bones (where each bone contains 2 limbs)
typedef enum Overcoat_BoneIndex {
    OVERCOAT_BONE_ROOT_BACKLIMB_A,              // Root & Back Limb A
    OVERCOAT_BONE_BACKLIMB_A_BACKLIMB_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_BACKLIMB_B_BACKLIMB_C,
    OVERCOAT_BONE_BACKLIMB_C_BACKLIMB_D,
    OVERCOAT_BONE_BACKLIMB_D_BACKLIMB_E,
    OVERCOAT_BONE_BACKLIMB_E_BACKLIMB_F,
    OVERCOAT_BONE_BACKLIMB_F_BACKLIMB_G,
    OVERCOAT_BONE_BACKLIMB_G_BACKLIMB_H,
    OVERCOAT_BONE_BACKLIMB_H_BACKLIMB_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB0_A,             // Root & Left Limb 0 A
    OVERCOAT_BONE_LEFTLIMB0_A_LEFTLIMB0_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB0_B_LEFTLIMB0_C,
    OVERCOAT_BONE_LEFTLIMB0_C_LEFTLIMB0_D,
    OVERCOAT_BONE_LEFTLIMB0_D_LEFTLIMB0_E,
    OVERCOAT_BONE_LEFTLIMB0_E_LEFTLIMB0_F,
    OVERCOAT_BONE_LEFTLIMB0_F_LEFTLIMB0_G,
    OVERCOAT_BONE_LEFTLIMB0_G_LEFTLIMB0_H,
    OVERCOAT_BONE_LEFTLIMB0_H_LEFTLIMB0_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB1_A,             // Root & Left Limb 1 A
    OVERCOAT_BONE_LEFTLIMB1_A_LEFTLIMB1_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB1_B_LEFTLIMB1_C,
    OVERCOAT_BONE_LEFTLIMB1_C_LEFTLIMB1_D,
    OVERCOAT_BONE_LEFTLIMB1_D_LEFTLIMB1_E,
    OVERCOAT_BONE_LEFTLIMB1_E_LEFTLIMB1_F,
    OVERCOAT_BONE_LEFTLIMB1_F_LEFTLIMB1_G,
    OVERCOAT_BONE_LEFTLIMB1_G_LEFTLIMB1_H,
    OVERCOAT_BONE_LEFTLIMB1_H_LEFTLIMB1_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB2_A,             // Root & Left Limb 2 A
    OVERCOAT_BONE_LEFTLIMB2_A_LEFTLIMB2_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB2_B_LEFTLIMB2_C,
    OVERCOAT_BONE_LEFTLIMB2_C_LEFTLIMB2_D,
    OVERCOAT_BONE_LEFTLIMB2_D_LEFTLIMB2_E,
    OVERCOAT_BONE_LEFTLIMB2_E_LEFTLIMB2_F,
    OVERCOAT_BONE_LEFTLIMB2_F_LEFTLIMB2_G,
    OVERCOAT_BONE_LEFTLIMB2_G_LEFTLIMB2_H,
    OVERCOAT_BONE_LEFTLIMB2_H_LEFTLIMB2_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB3_A,             // Root & Left Limb 3 A
    OVERCOAT_BONE_LEFTLIMB3_A_LEFTLIMB3_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB3_B_LEFTLIMB3_C,
    OVERCOAT_BONE_LEFTLIMB3_C_LEFTLIMB3_D,
    OVERCOAT_BONE_LEFTLIMB3_D_LEFTLIMB3_E,
    OVERCOAT_BONE_LEFTLIMB3_E_LEFTLIMB3_F,
    OVERCOAT_BONE_LEFTLIMB3_F_LEFTLIMB3_G,
    OVERCOAT_BONE_LEFTLIMB3_G_LEFTLIMB3_H,
    OVERCOAT_BONE_LEFTLIMB3_H_LEFTLIMB3_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB4_A,             // Root & Left Limb 4 A
    OVERCOAT_BONE_LEFTLIMB4_A_LEFTLIMB4_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB4_B_LEFTLIMB4_C,
    OVERCOAT_BONE_LEFTLIMB4_C_LEFTLIMB4_D,
    OVERCOAT_BONE_LEFTLIMB4_D_LEFTLIMB4_E,
    OVERCOAT_BONE_LEFTLIMB4_E_LEFTLIMB4_F,
    OVERCOAT_BONE_LEFTLIMB4_F_LEFTLIMB4_G,
    OVERCOAT_BONE_LEFTLIMB4_G_LEFTLIMB4_H,
    OVERCOAT_BONE_LEFTLIMB4_H_LEFTLIMB4_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB5_A,             // Root & Left Limb 5 A
    OVERCOAT_BONE_LEFTLIMB5_A_LEFTLIMB5_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB5_B_LEFTLIMB5_C,
    OVERCOAT_BONE_LEFTLIMB5_C_LEFTLIMB5_D,
    OVERCOAT_BONE_LEFTLIMB5_D_LEFTLIMB5_E,
    OVERCOAT_BONE_LEFTLIMB5_E_LEFTLIMB5_F,
    OVERCOAT_BONE_LEFTLIMB5_F_LEFTLIMB5_G,
    OVERCOAT_BONE_LEFTLIMB5_G_LEFTLIMB5_H,
    OVERCOAT_BONE_LEFTLIMB5_H_LEFTLIMB5_I,
    OVERCOAT_BONE_LEFTLIMB5_I_LEFTLIMB5_J,
    OVERCOAT_BONE_LEFTLIMB5_J_LEFTLIMB5_K,
    OVERCOAT_BONE_LEFTLIMB5_K_LEFTLIMB5_L,
    OVERCOAT_BONE_ROOT_LEFTLIMB6_A,             // Root & Left Limb 6 A
    OVERCOAT_BONE_LEFTLIMB6_A_LEFTLIMB6_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB6_B_LEFTLIMB6_C,
    OVERCOAT_BONE_LEFTLIMB6_C_LEFTLIMB6_D,
    OVERCOAT_BONE_LEFTLIMB6_D_LEFTLIMB6_E,
    OVERCOAT_BONE_LEFTLIMB6_E_LEFTLIMB6_F,
    OVERCOAT_BONE_LEFTLIMB6_F_LEFTLIMB6_G,
    OVERCOAT_BONE_LEFTLIMB6_G_LEFTLIMB6_H,
    OVERCOAT_BONE_LEFTLIMB6_H_LEFTLIMB6_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB7_A,             // Root & Left Limb 7 A
    OVERCOAT_BONE_LEFTLIMB7_A_LEFTLIMB7_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB7_B_LEFTLIMB7_C,
    OVERCOAT_BONE_LEFTLIMB7_C_LEFTLIMB7_D,
    OVERCOAT_BONE_LEFTLIMB7_D_LEFTLIMB7_E,
    OVERCOAT_BONE_LEFTLIMB7_E_LEFTLIMB7_F,
    OVERCOAT_BONE_LEFTLIMB7_F_LEFTLIMB7_G,
    OVERCOAT_BONE_LEFTLIMB7_G_LEFTLIMB7_H,
    OVERCOAT_BONE_LEFTLIMB7_H_LEFTLIMB7_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB8_A,             // Root & Left Limb 8 A
    OVERCOAT_BONE_LEFTLIMB8_A_LEFTLIMB8_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB8_B_LEFTLIMB8_C,
    OVERCOAT_BONE_LEFTLIMB8_C_LEFTLIMB8_D,
    OVERCOAT_BONE_LEFTLIMB8_D_LEFTLIMB8_E,
    OVERCOAT_BONE_LEFTLIMB8_E_LEFTLIMB8_F,
    OVERCOAT_BONE_LEFTLIMB8_F_LEFTLIMB8_G,
    OVERCOAT_BONE_LEFTLIMB8_G_LEFTLIMB8_H,
    OVERCOAT_BONE_LEFTLIMB8_H_LEFTLIMB8_I,
    OVERCOAT_BONE_ROOT_LEFTLIMB9_A,             // Root & Left Limb 9 A
    OVERCOAT_BONE_LEFTLIMB9_A_LEFTLIMB9_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_LEFTLIMB9_B_LEFTLIMB9_C,
    OVERCOAT_BONE_LEFTLIMB9_C_LEFTLIMB9_D,
    OVERCOAT_BONE_LEFTLIMB9_D_LEFTLIMB9_E,
    OVERCOAT_BONE_LEFTLIMB9_E_LEFTLIMB9_F,
    OVERCOAT_BONE_LEFTLIMB9_F_LEFTLIMB9_G,
    OVERCOAT_BONE_LEFTLIMB9_G_LEFTLIMB9_H,
    OVERCOAT_BONE_LEFTLIMB9_H_LEFTLIMB9_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB0_A,             // Root & Right Limb 0 A
    OVERCOAT_BONE_RIGHTLIMB0_A_RIGHTLIMB0_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB0_B_RIGHTLIMB0_C,
    OVERCOAT_BONE_RIGHTLIMB0_C_RIGHTLIMB0_D,
    OVERCOAT_BONE_RIGHTLIMB0_D_RIGHTLIMB0_E,
    OVERCOAT_BONE_RIGHTLIMB0_E_RIGHTLIMB0_F,
    OVERCOAT_BONE_RIGHTLIMB0_F_RIGHTLIMB0_G,
    OVERCOAT_BONE_RIGHTLIMB0_G_RIGHTLIMB0_H,
    OVERCOAT_BONE_RIGHTLIMB0_H_RIGHTLIMB0_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB1_A,             // Root & Left Limb 1 A
    OVERCOAT_BONE_RIGHTLIMB1_A_RIGHTLIMB1_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB1_B_RIGHTLIMB1_C,
    OVERCOAT_BONE_RIGHTLIMB1_C_RIGHTLIMB1_D,
    OVERCOAT_BONE_RIGHTLIMB1_D_RIGHTLIMB1_E,
    OVERCOAT_BONE_RIGHTLIMB1_E_RIGHTLIMB1_F,
    OVERCOAT_BONE_RIGHTLIMB1_F_RIGHTLIMB1_G,
    OVERCOAT_BONE_RIGHTLIMB1_G_RIGHTLIMB1_H,
    OVERCOAT_BONE_RIGHTLIMB1_H_RIGHTLIMB1_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB2_A,             // Root & Left Limb 2 A
    OVERCOAT_BONE_RIGHTLIMB2_A_RIGHTLIMB2_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB2_B_RIGHTLIMB2_C,
    OVERCOAT_BONE_RIGHTLIMB2_C_RIGHTLIMB2_D,
    OVERCOAT_BONE_RIGHTLIMB2_D_RIGHTLIMB2_E,
    OVERCOAT_BONE_RIGHTLIMB2_E_RIGHTLIMB2_F,
    OVERCOAT_BONE_RIGHTLIMB2_F_RIGHTLIMB2_G,
    OVERCOAT_BONE_RIGHTLIMB2_G_RIGHTLIMB2_H,
    OVERCOAT_BONE_RIGHTLIMB2_H_RIGHTLIMB2_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB3_A,             // Root & Left Limb 3 A
    OVERCOAT_BONE_RIGHTLIMB3_A_RIGHTLIMB3_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB3_B_RIGHTLIMB3_C,
    OVERCOAT_BONE_RIGHTLIMB3_C_RIGHTLIMB3_D,
    OVERCOAT_BONE_RIGHTLIMB3_D_RIGHTLIMB3_E,
    OVERCOAT_BONE_RIGHTLIMB3_E_RIGHTLIMB3_F,
    OVERCOAT_BONE_RIGHTLIMB3_F_RIGHTLIMB3_G,
    OVERCOAT_BONE_RIGHTLIMB3_G_RIGHTLIMB3_H,
    OVERCOAT_BONE_RIGHTLIMB3_H_RIGHTLIMB3_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB4_A,             // Root & Left Limb 4 A
    OVERCOAT_BONE_RIGHTLIMB4_A_RIGHTLIMB4_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB4_B_RIGHTLIMB4_C,
    OVERCOAT_BONE_RIGHTLIMB4_C_RIGHTLIMB4_D,
    OVERCOAT_BONE_RIGHTLIMB4_D_RIGHTLIMB4_E,
    OVERCOAT_BONE_RIGHTLIMB4_E_RIGHTLIMB4_F,
    OVERCOAT_BONE_RIGHTLIMB4_F_RIGHTLIMB4_G,
    OVERCOAT_BONE_RIGHTLIMB4_G_RIGHTLIMB4_H,
    OVERCOAT_BONE_RIGHTLIMB4_H_RIGHTLIMB4_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB5_A,             // Root & Left Limb 5 A
    OVERCOAT_BONE_RIGHTLIMB5_A_RIGHTLIMB5_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB5_B_RIGHTLIMB5_C,
    OVERCOAT_BONE_RIGHTLIMB5_C_RIGHTLIMB5_D,
    OVERCOAT_BONE_RIGHTLIMB5_D_RIGHTLIMB5_E,
    OVERCOAT_BONE_RIGHTLIMB5_E_RIGHTLIMB5_F,
    OVERCOAT_BONE_RIGHTLIMB5_F_RIGHTLIMB5_G,
    OVERCOAT_BONE_RIGHTLIMB5_G_RIGHTLIMB5_H,
    OVERCOAT_BONE_RIGHTLIMB5_H_RIGHTLIMB5_I,
    OVERCOAT_BONE_RIGHTLIMB5_I_RIGHTLIMB5_J,
    OVERCOAT_BONE_RIGHTLIMB5_J_RIGHTLIMB5_K,
    OVERCOAT_BONE_RIGHTLIMB5_K_RIGHTLIMB5_L,
    OVERCOAT_BONE_ROOT_RIGHTLIMB6_A,             // Root & Left Limb 6 A
    OVERCOAT_BONE_RIGHTLIMB6_A_RIGHTLIMB6_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB6_B_RIGHTLIMB6_C,
    OVERCOAT_BONE_RIGHTLIMB6_C_RIGHTLIMB6_D,
    OVERCOAT_BONE_RIGHTLIMB6_D_RIGHTLIMB6_E,
    OVERCOAT_BONE_RIGHTLIMB6_E_RIGHTLIMB6_F,
    OVERCOAT_BONE_RIGHTLIMB6_F_RIGHTLIMB6_G,
    OVERCOAT_BONE_RIGHTLIMB6_G_RIGHTLIMB6_H,
    OVERCOAT_BONE_RIGHTLIMB6_H_RIGHTLIMB6_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB7_A,             // Root & Left Limb 7 A
    OVERCOAT_BONE_RIGHTLIMB7_A_RIGHTLIMB7_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB7_B_RIGHTLIMB7_C,
    OVERCOAT_BONE_RIGHTLIMB7_C_RIGHTLIMB7_D,
    OVERCOAT_BONE_RIGHTLIMB7_D_RIGHTLIMB7_E,
    OVERCOAT_BONE_RIGHTLIMB7_E_RIGHTLIMB7_F,
    OVERCOAT_BONE_RIGHTLIMB7_F_RIGHTLIMB7_G,
    OVERCOAT_BONE_RIGHTLIMB7_G_RIGHTLIMB7_H,
    OVERCOAT_BONE_RIGHTLIMB7_H_RIGHTLIMB7_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB8_A,             // Root & Left Limb 8 A
    OVERCOAT_BONE_RIGHTLIMB8_A_RIGHTLIMB8_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB8_B_RIGHTLIMB8_C,
    OVERCOAT_BONE_RIGHTLIMB8_C_RIGHTLIMB8_D,
    OVERCOAT_BONE_RIGHTLIMB8_D_RIGHTLIMB8_E,
    OVERCOAT_BONE_RIGHTLIMB8_E_RIGHTLIMB8_F,
    OVERCOAT_BONE_RIGHTLIMB8_F_RIGHTLIMB8_G,
    OVERCOAT_BONE_RIGHTLIMB8_G_RIGHTLIMB8_H,
    OVERCOAT_BONE_RIGHTLIMB8_H_RIGHTLIMB8_I,
    OVERCOAT_BONE_ROOT_RIGHTLIMB9_A,             // Root & Left Limb 9 A
    OVERCOAT_BONE_RIGHTLIMB9_A_RIGHTLIMB9_B,        // Back Limb A to Back Limb B
    OVERCOAT_BONE_RIGHTLIMB9_B_RIGHTLIMB9_C,
    OVERCOAT_BONE_RIGHTLIMB9_C_RIGHTLIMB9_D,
    OVERCOAT_BONE_RIGHTLIMB9_D_RIGHTLIMB9_E,
    OVERCOAT_BONE_RIGHTLIMB9_E_RIGHTLIMB9_F,
    OVERCOAT_BONE_RIGHTLIMB9_F_RIGHTLIMB9_G,
    OVERCOAT_BONE_RIGHTLIMB9_G_RIGHTLIMB9_H,
    OVERCOAT_BONE_RIGHTLIMB9_H_RIGHTLIMB9_I,
    OVERCOAT_BONE_MAX  
} Overcoat_BoneIndex;

// Overcoat struct 
struct Overcoat;

typedef void (*OvercoatActionFunc)(struct Overcoat*, struct PlayState*);

typedef struct Overcoat {
    Actor actor;
    SkelAnime skelAnime;
    Vec3s jointTable[GOVERCOATSKEL_NUM_LIMBS];
    Vec3s morphTable[GOVERCOATSKEL_NUM_LIMBS];
    Vec3f bodyPartsPos[OVERCOAT_BODYPART_MAX];
    PhysObject physics;
    PhysSphereCollider prevSpheres[OVERCOAT_SUBSTEP_COLLIDER_COUNT];
    PhysSphereCollider targetSpheres[OVERCOAT_SUBSTEP_COLLIDER_COUNT];
    const PhysChainRotationPreset* pendingResetPreset;  // Preset to use for the next shape rebuild
    u8 wasTransformingIntoGiant;
    u8 wasGiant;
    u8 wasKamaroDancing;
    /* Backing arrays for physics struct object */
	Vec3f prevPins[OVERCOAT_BODYPART_MAX];
	Vec3f targetPins[OVERCOAT_BODYPART_MAX];
	f32 targetLengths[OVERCOAT_BONE_MAX];
	Vec3f outwardDirs[OVERCOAT_CHAIN_COUNT];
	u8 outwardReady[OVERCOAT_CHAIN_COUNT];
	PhysCapsuleCollider preparedCapsules[OVERCOAT_CAPSULE_CAPACITY];
    /* Phys limbs and bones belonging to this overcoat instance */
    PhysLimb limbs[OVERCOAT_BODYPART_MAX];
    PhysBone bones[OVERCOAT_BONE_MAX];
    /* Pointers used by the existing physics functions */
    PhysLimb* physLimbs[OVERCOAT_BODYPART_MAX];
    PhysBone* physBones[OVERCOAT_BONE_MAX];
} Overcoat;


void Overcoat_Init(Actor* thisx, PlayState* play);
void Overcoat_Destroy(Actor* thisx, PlayState* play);
void Overcoat_Update(Actor* thisx, PlayState* play);
void Overcoat_Draw(Actor* thisx, PlayState* play); 

u8 Overcoat_IsFastRidingOrSpurring(Player* player);
u8 Overcoat_IsKamaroDancing(Player* player);
u8 Overcoat_IsMountingEpona(Player* player);
u8 Overcoat_IsInFirstPerson(PlayState* play, Player* player);
u8 Overcoat_IsRolling(Player* player);
u8 Overcoat_IsClimbingFromLedge(Player* player);
u8 Overcoat_IsSpinAttacking(Player* player);
u8 Overcoat_IsSpinAttackCanceling(Player* player);
u8 Overcoat_IsEnteringCrouchShield(Player* player);

#endif