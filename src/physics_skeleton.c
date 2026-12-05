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

#include "physics_skeleton.h"
#include "customMath.h"
#include "math.h"


/***********************************************************************

	Macros

***********************************************************************/

/*
=================
Calculation Macros
=================
*/

#define PHYS_SKEL_EPSILON 0.000001f


/***********************************************************************

	Skeleton Manipulation

***********************************************************************/

/**
 * @brief Place the physics actor at its starting attachment position and initialize its skeleton root.
 *
 * The caller supplies the attachment's world position available during actor initialization. The physics 
 * object's actor inherits the player's shape and world rotations. Its skeleton starts with the supplied 
 * position in the root position entry and zero rotation in the root rotation entry.
 *
 * @param physActor         Physics object actor that owns the physics skeleton
 * @param playerActor       Player actor whose shape and world rotations are copied
 * @param initialWorldPos   Initial world position chosen for the physics object's attachment
 * @param jointTable        Physics object actor's skeleton's joint table
 * @param rootPosIndex      Joint table index that stores the skeleton's root position
 * @param rootRotIndex      Joint table index that stores the skeleton's root rotation
 */
void PhysSkel_InitRootPose(Actor* physActor, const Actor* playerActor, Vec3f initialWorldPos,
    Vec3s jointTable[], s16 rootPosIndex, s16 rootRotIndex) {
    // Place the physics actor at the attachment and copy the player's rotations.
    physActor->world.pos = initialWorldPos;
    physActor->shape.rot = playerActor->shape.rot;
    physActor->world.rot = playerActor->world.rot;

    // Set the skeleton root to the same initial position with zero joint rotation.
    Math_Vec3f_ToVec3s(&jointTable[rootPosIndex], &physActor->world.pos);
    jointTable[rootRotIndex] = (Vec3s){ 0, 0, 0 };
}


/**
 * @brief Calculate a skeleton joint's X and Y rotation from the direction between a phys bone's two limbs.
 *
 * The direction passed to this function is already relative to the parent joint. Its Y component indicates 
 * how far the bone points up or down, and its X and Z components determine which way it points horizontally.
 *
 * Note: For Jackie, belt strap hook uses this calculation for every joint controlled by physics. The ponytail 
 * and overcoat use it for the joints below the first pinned limb in each chain.
 *
 * @param localDir  Direction from phys limb_a to phys limb_b relative to the parent joint.
 * @param jointRot  Skeleton joint rotation to update, in binary angles.
 */
static void PhysSkel_RotateXY(Vec3f* localDir, Vec3s* jointRot) {
    // Get horizontal distance between the phys limbs relative to the parent joint. This is the length of the 
    // direction along the X and Z plane.
    f32 horizontal = sqrtf((localDir->x * localDir->x) + (localDir->z * localDir->z));

    // Calculate X rotation from the bone's vertical and horizontal components.
    jointRot->x = Math_Atan2S_XY(horizontal, localDir->y);

    // When phys bone points straight up or down, its horizontal direction is too small to determine Y rotation. 
    // Keep the existing Y rotation.
    if (horizontal > PHYS_SKEL_EPSILON) {
        jointRot->y = Math_Atan2S_XY(-localDir->z, -localDir->x);
    }

    jointRot->z = 0;
}


/**
 * @brief Calculate the skeleton joint rotation at a chain's pinned limb so that its child points toward the 
 * first unpinned phys limb.
 * 
 * This function calculates rotation from the default direction to the direction supplied by the phys bone. 
 * It then converts rotation into X, Y, and Z binary angles stored in skeleton's joint table.
 * 
 * Note:
 * 
 * For ponytail and overcoat, child's default joint offset points along negative Z axis relative to this joint. 
 * For example, ponytail's second limb has default offset of { 0, 0, -206 } from the first limb.
 *
 * @param localDir  Direction from pinned phys limb to its first unpinned child, relative to pinned joint's parent.
 * @param jointRot  Rotation of skeleton joint at the pinned limb.
 */
static void PhysSkel_RotateFromPinned(Vec3f* localDir, Vec3s* jointRot) {
    // Find length of direction vector of phys bone
    f32 lengthSquared = Math3D_Vec3fMagnitudeSq(localDir);

    // If the two limbs are too close to determine a direction, keep the joint's existing rotation.
    if (lengthSquared < PHYS_SKEL_EPSILON) {
        return;
    }

    // Normalize the direction vector so that length is removed and only its direction affects rotation.
    f32 inverseLength = 1.f / sqrtf(lengthSquared);
    f32 dx = localDir->x * inverseLength;
    f32 dy = localDir->y * inverseLength;
    f32 dz = localDir->z * inverseLength;

    // In idle, this bone rests in a pure -Z direction (essentially {0, 0, -1})
	// A quaternion needs to be used to find axis in 3D space on limb A that allows current direction of bone 
	// from limb A to be rotated to the direction of the phys bone.
	// This is done with cross product: 
	// axis = current bone direction {0, 0, -1} 	X	target phys bone direction {dx, dy, dz}
	// | i	j	k |
	// | 0	0	-1|	= (dy, -dx, 0)
	// |dx	dy	dz|
    f32 qx = dy;
    f32 qy = -dx;
    //f32 qz = 0;

    // Find rotation amount on axis {qx, qy, qz}
	// Dot product of current bone direction * target phys bone direction
    f32 qw = 1.f - dz;
    // Length of quaternion ^ 2
    f32 quatLengthSquared = (qx * qx) + (qy * qy) + (qw * qw);

    // If the target phys bone direction points towards +Z, then quaternion length becomes very nearly 0
    if (quatLengthSquared < PHYS_SKEL_EPSILON) {
        // -180 degree rotation around X-axis
        *jointRot = (Vec3s){ -32768, 0, 0 };
        return;
    }

    // Normalize quaternion {qx, qy, qz, qw}
    f32 inverseQuatLength = 1.f / sqrtf(quatLengthSquared);
    qx *= inverseQuatLength;
    qy *= inverseQuatLength;
    //qz *= inverseQuatLength;    // irrelevant since it's 0
    qw *= inverseQuatLength;

    // Convert normalized quaternion into rotation matrix
	//	| 1 - 2y^2 - 2z^2			2xy - 2wz			2xz + 2wy	| 
	//	|		2xy + 2wz		1- 2x^2 - 2z^2			2yz - 2wz	|
	//	| 		2xz - 2wy			2yz + 2wx		1 - 2x^2 - 2y^2 |
    f32 xx = 1.f - (2.f * (qy * qy));
    f32 yx = 2.f * (qx * qy);
    f32 zx = -2.f * (qy * qw);

    f32 yy = 1.f - (2.f * (qx * qx));
    f32 zy = 2.f * (qx * qw);

    f32 yz = -2.f * (qx * qw);
    f32 zz = 1.f - (2.f * (qx * qx)) - (2.f * (qy * qy));

    // In this rotation matrix...
	// 1st column: xx, yx, and zx describe where limb A's x-axis would point in limb A's idle 3D grid (-Z) after rotation
	// 2nd column: xy, yy, and zy describe where limb A's y-axis would point in limb A's idle 3D grid (-Z) after rotation
	// 3rd column: xz, yz, and zz describe where limb A's z-axis would point in limb A's idle 3D grid (-Z) after rotation

    // Convert to the regular ZYX angles expected by the joint table of ponytail
	// Find length of rotated x-axis on XY plane only
    f32 horizontal = sqrtf((xx * xx) + (yx * yx));

    // Find rotation by y-axis based on rotation of x-axis on 3d grid relative to limb A's idle rotation (-Z)
    jointRot->y = Math_Atan2S_XY(horizontal, -zx);

    // Normal case, where rotated x-axis' length is greater than 0 on XY plane
    if (horizontal > PHYS_SKEL_EPSILON) {
        // Find rotation by x-axis using y-axis' z position (sin(x)) and z-axis' z position (cos(x))
		// This is possible because zy = cos(y) * sin(x) and zz = cos(y) * cos(x)
        jointRot->x = Math_Atan2S_XY(zz, zy);
        // Find rotation by z-axis using x-axis' rotation 
        jointRot->z = Math_Atan2S_XY(xx, yx);
    } 
    // Edge case, where rotated x-axis' length is essentially 0 on XY plane
    else {
        // Find rotation by x-axis using y-axis' y position and z-axis' -y position
        jointRot->x = Math_Atan2S_XY(yy, -yz);
        // Find rotation by z-axis using x-axis' rotation; it's 0 because there is essentially no line on XY plane
        jointRot->z = 0;
    }
}


/**
 * @brief Rotate the skeleton joints belonging to input phys chain of phys limbs.
 *
 * On entry, the current matrix contains the rotation shared by all chains at the skeleton root. After each joint 
 * is processed, its rotation is applied to the matrix so the next joint inherits its parent's rotation.
 *
 * @param jointTable        Skeleton joint table to update.
 * @param physBones         Phys bones for the entire physics object.
 * @param physChain         Phys chain of phys bones to rotate
 * @param firstBoneRotation Calculation to use for bone connecting this chain's pinned limb to its first unpinned limb.
 */
static void PhysSkel_RotateChain(Vec3s jointTable[], PhysBone* physBones[], const PhysLimbChain* physChain, 
    PhysFirstBoneRotation firstBoneRotation) {
    Vec3f zero = { 0.f, 0.f, 0.f };

    // startBone connects the physics object's shared root to the input phys chain's pinned limb.
    // Begin with the following bone (from the pinned limb to its child)
    int firstBoneIdx = physChain->startBone + 1;
    int endBoneIdx = physChain->startBone + physChain->limbCount;

    // Save the root orientation before applying this chain's joint rotations.
    Matrix_Push();

    // Rotate every skel bone in input chain according to matching phys bone (except phys bone with 2 pinned limbs)
    for (int boneIdx = firstBoneIdx; boneIdx < endBoneIdx; boneIdx++) {
        // Point to current phys bone in the input chain
        PhysBone* currPhysBone = physBones[boneIdx];

        // jointTable[boneIdx + 1] is the joint at limb_a. Rotating it changes where its child, limb_b, points.
        Vec3s* jointRot = &jointTable[boneIdx + 1];
        Vec3f worldDir = { 0.f, 0.f, 0.f };             // Direction of phys bone in respect to world
        Vec3f localDir = { 0.f, 0.f, 0.f };             // Direction of phys bone in respect to limb A

        // Find world direction of current phys bone by doing:   worldDir = limb_b position - limb_a position
        Math_Vec3f_Diff(&currPhysBone->limb_b->curr_pos, &currPhysBone->limb_a->curr_pos, &worldDir);

        // Find length^2 of current phys bone in respect to world
        f32 lengthSquared = Math3D_Vec3fMagnitudeSq(&worldDir);

        // If length of target phys bone is not 0, then translate world direction of phys bone into local direction 
        // in respect to target phys bone's limb A 
        if (!(currPhysBone->limb_a->pinned && currPhysBone->limb_b->pinned) && lengthSquared > PHYS_SKEL_EPSILON) {
            // The joint table stores rotation relative to the parent joint.
            // Convert the world direction into that parent's coordinates before calculating the joint's angles.
            MtxF* bone_limbA = Matrix_GetCurrent();
            CustomMath_Vec3f_InverseTransformDirection(bone_limbA, &worldDir, &localDir);

            // For bone where limb A is pinned and limb B is unpinned, rotate with shortest possible rotation.
			// Limitations are set for bone with pinned limb A to avoid rotation that visually looks incorrect
            if (boneIdx == firstBoneIdx && firstBoneRotation == PHYS_FIRST_BONE_ROTATE_FROM_PINNED) {
                PhysSkel_RotateFromPinned(&localDir, jointRot);
            } 
            // For every other bone where both limb A and limb B are unpinned, calculate rotation with more freedom
            else {
                PhysSkel_RotateXY(&localDir, jointRot);
            }
        }

        // Apply this joint's rotation even if its angles stayed the same.
        // The next joint still inherits them. Translation is zero because only the parent's orientation is needed
        // to convert a direction.
        Matrix_TranslateRotateZYX(&zero, jointRot);
    }

    // Restore the root orientation for the next independent chain.
    Matrix_Pop();
}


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
void PhysSkel_RotateJoints(Vec3s actorShapeRot, Vec3s jointTable[], s16 rootRotIndex, PhysBone* physBones[], 
    const PhysLimbChain physChains[], int chainCount, PhysFirstBoneRotation firstBoneRotation) {
    Vec3f zero = { 0.f, 0.f, 0.f };

    // Save the caller's matrix before setting up the skeleton root.
    Matrix_Push();

    // Apply actor's shape rotation to matrix
    Matrix_SetTranslateRotateYXZ(0.f, 0.f, 0.f, &actorShapeRot);
    // Now apply skeleton root's rotation to matrix
    Matrix_TranslateRotateZYX(&zero, &jointTable[rootRotIndex]);

    // Each chain of physics object begins with same root orientation.
    for (int chainIdx = 0; chainIdx < chainCount; chainIdx++) {
        PhysSkel_RotateChain(jointTable, physBones, &physChains[chainIdx], firstBoneRotation);
    }

    // Pop matrix
    Matrix_Pop();
}