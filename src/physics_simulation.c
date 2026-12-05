/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Physics simulation system using verlet integration and Majora's Mask's skeleton

========================================================================
*/

#include "physics_simulation.h"
#include "customMath.h"
#include "math.h"


/*
=================
Zero Macros
=================
*/

#define PHYS_SIM_EPSILON1   0.000001f
#define PHYS_SIM_EPSILON2   0.00000001f


/***********************************************************************

	Physics System using Verlet Integration and MM Skeleton

***********************************************************************/

/**
 * @brief Reduce the distance of two neighboring phys limbs down to the input distance limit
 * 
 * This function first checks to see if the distance between the two phys limbs are exceeding the 
 * input distance limit. If the distance between the two phys limbs does exceed the limit, then the
 * positions of the two phys limbs are re-calculated so that the distance is at the maximum distance.
 * 
 * @param physLimbA     First phys limb
 * @param physLimbB     Second phys limb
 * @param maxDistance   Max distance limit between the two neighboring phys limbs
 */
static void PhysSim_LimitSidewaysDistance(PhysLimb* physLimbA, PhysLimb* physLimbB, f32 maxDistance) {
    // Only run this function if both phys limbs are unpinned and the distance limit is greater than 0.
    if (physLimbA->pinned || physLimbB->pinned || maxDistance < 0.f) {
        return;
    }

    // Find directional vector from phys limb A to phys limb B.
    Vec3f directionalVec = {0.f, 0.f, 0.f};
    Math_Vec3f_Diff(&physLimbB->curr_pos, &physLimbA->curr_pos, &directionalVec);

    // Square the directional vector and check if it's valid
    f32 distanceSq = (directionalVec.x * directionalVec.x) +
        (directionalVec.y * directionalVec.y) + (directionalVec.z * directionalVec.z);

    // If the distance from phys limb A and phys limb B are essentially not 0 and also greater than the 
    // max distance limit, then move forward with the function to reduce the distance.
    if (distanceSq <= maxDistance * maxDistance || distanceSq < PHYS_SIM_EPSILON2) {
        return;
    }

    // Get the actual distance between the two neighboring phys limbs along that directional vector
    f32 distance = sqrtf(distanceSq);

    // Find the scale value needed to reduce the distance between the two neighboring phys limbs to the 
    // max distance limit. Note that this scale will be applied to both phys limbs.
    f32 correctionScale = 0.5f * (distance - maxDistance) / distance;

    // Scale the directional vector down by the scale value.
    Vec3f correctedDirVec = {0.f, 0.f, 0.f};
    Math_Vec3f_ScaleAndStore(&directionalVec, correctionScale, &correctedDirVec);

    // Apply the scaled directional vector to both phys limbs.
    Math_Vec3f_Sum(&physLimbA->curr_pos, &correctedDirVec, &physLimbA->curr_pos);
    Math_Vec3f_Diff(&physLimbB->curr_pos, &correctedDirVec, &physLimbB->curr_pos);
}


void PhysSim_SolveFrame(PhysSimFrame* physSimFrame, PhysSimHistory* physSimHistory) {
    /********************************
     Set up target positions of current frame
    ********************************/
    // Determine number of substeps for this physics object in this frame.
    // Each substep simulates a user-defined fraction of the time between the previous frame and the current 
    // frame. This allows Verlet Integration, constraints, and collisions to be solved through smaller, more 
    // gradual changes in position instead of one large frame-to-frame change.
	// This helps reduce the chances of some phys chains (like Jackie's overcoat's phys chains) from clipping
    // through the colliders, as change in position would be measured several times within a frame as opposed 
    // to only twice: at the previous frame and the current frame.
    int phys_substeps;
    if (physSimFrame->substeps > 0) {
        phys_substeps = physSimFrame->substeps;
    }
    else {
        phys_substeps = 1;
    }

    // Divide one frame (delta time for Verlet Integration) into smaller substeps.
    f32 dt = 1.f / phys_substeps;

    // Store current scale as the target scale for this current frame.
    f32 targetScale = fabsf(physSimFrame->scale);

    // Set up phys obj's forward, down, and left directions axes in world space.
    Vec3f targetForward = physSimFrame->axes.forwardDir;
    Vec3f targetDown = physSimFrame->axes.downDir;
    PhysDirectionFrame axes = physSimFrame->axes;

    /********************************
     Save target colliders' state in current frame
    ********************************/
	// Save each collider's target position and radius for current frame. During the substeps, the colliders 
    // will move from their position in the previous frame to their target position in the current frame, 
    // substep by substep.
    for (int c = 0; c < physSimFrame->interpolatedCount; c++) {
        physSimFrame->targetSpheres[c] = *physSimFrame->interpolated[c];
    }

    /********************************
     Save phys limbs' target positions in current frame
    ********************************/
	// Save each phys limb's target world positions at the current frame.
    for (int i = 0; i < physSimFrame->limbCount; i++) {
        physSimFrame->targetPins[i] = physSimFrame->physlimbs[i]->curr_pos;
    }

    /********************************
     Initialize previous frame's history
    ********************************/
	// If there is no valid previous-frame physics history, use the current frame's target values as 
    // both the previous frame and current frame values.
	// This prevents the first set of substeps from interpolating from outdated or invalid state.
    if (!physSimHistory->ready) {
        // Treat each collider's current frame target state as previous frame state
		// This makes collider start in the correct place instead of moving from unintended positions
        for (int currSphereCol = 0; currSphereCol < physSimFrame->interpolatedCount; currSphereCol++) {
            physSimFrame->prevSpheres[currSphereCol] = physSimFrame->targetSpheres[currSphereCol];
        }

        // Initialize starting positions of phys limbs.
        for (int i = 0; i < physSimFrame->limbCount; i++) {
            // If the phys limb is pinned and it has no valid previous frame, start this phys limb at its current 
            // frame's target position.
            if (physSimFrame->physlimbs[i]->pinned) {
                physSimFrame->prevPins[i] = physSimFrame->targetPins[i];
            }
            // Remove any old Verlet Integration movement from the phys limb by assigning current frame's target 
            // position as the phys previous position
            physSimFrame->physlimbs[i]->prev_pos = physSimFrame->physlimbs[i]->curr_pos;
        }

        // Use current frame's target directions (described in world space) and scale as previous frame's values. 
        // This is only done when a valid previous frame does not exist, so the first substeps do not interpolate 
        // from outdated directions or actor scale.
        Math_Vec3f_Copy(&physSimHistory->prevForward, &targetForward);
        Math_Vec3f_Copy(&physSimHistory->prevDown, &targetDown);
        physSimHistory->prevScale = targetScale;

        // Save the current y-axis rotation along world space as previous frame's y-axis rotation
        physSimHistory->prevYaw = physSimFrame->yaw;
    }

    /********************************
     Skip verlet for certain amount of yaw
    ********************************/
	// The turning animation of player (e.g. Link) has them just snap in the direction the control stick was 
    // heading to. This doesn't work well with Verlet integration, which specifically relies on 
	// actual movement/rotation of the player's body.
	// So, this part handles a situation where the body has to snap to a specific direction in one frame rather 
    // than properly rotate in one direction. If the direction along the y-axis (rotating left/right) is greater 
    // than what is defined for the input physSimFrame's maxYaw, then the verlet integration is skipped for 
    // this case.

    // Convert the max rotation along the y-axis (yaw) into s16 degrees.
    s16 maxYaw = physSimFrame->maxYaw;

    // Calculate the change in the phys object's facing angle since the previous frame
    s16 yawDelta = (s16)(physSimFrame->yaw - physSimHistory->prevYaw);

    // Check if the player's turn from previous frame to current frame was over the specified maxYaw.
    // The current change in yaw will be subtracted by the yaw limit (mawYaw) to determine how much of the 
    // rotation should forgo the verlet integration and just rotate along the physSimFrame's phys object.
    s16 yawToSkipVerlet = 0;
    // If current change in yaw is greater than the maxYaw, then record how much of the yaw should skip the 
    // verlet integration.
    if (yawDelta > maxYaw) {
        yawToSkipVerlet = yawDelta - maxYaw;
    }
    // If current change in yaw is less than the negative of maxYaw, then record how much the yaw should skip 
    // the verlet integration.
    else if (yawDelta < -maxYaw) {
        yawToSkipVerlet = yawDelta + maxYaw;
    }

    // If the player's yaw is greater than maxYaw, then show the verlet integration that would occur on the
    // physSimFrame's phys object up to specified maxYaw. Outside of the physics effect, the phys limbs along
    // with the colliders are then just rotated around the phys obj's root limb.
    if (yawToSkipVerlet != 0) {
        // Set the physSimFrame's phys obj's root limb as the point where the phys limbs would rotate around.
        Vec3f limbsPivotPoint = physSimFrame->prevPins[physSimFrame->rootIndex];

        // Rotate the entire phys object and its previous position together, essentially skipping the 
        // application of verlet integration on this amount of yaw rotation.
        for (int i = 0; i < physSimFrame->limbCount; i++) {
            // Pinned phys limb rotation
            if (physSimFrame->physlimbs[i]->pinned) {
                CustomMath_RotatePointAroundY(&physSimFrame->prevPins[i], &limbsPivotPoint, yawToSkipVerlet);
            }
            // Unpinned phys limb rotation (previous position also has to be rotated alongside to avoid
            // verlet integration caused by change in position, which is also essentially velocity)
            else {
                CustomMath_RotatePointAroundY(&physSimFrame->physlimbs[i]->curr_pos, &limbsPivotPoint, 
                    yawToSkipVerlet);
                CustomMath_RotatePointAroundY(&physSimFrame->physlimbs[i]->prev_pos, &limbsPivotPoint,
                    yawToSkipVerlet);
            }
        }

        // Rotate the previous frame's colliders positions and axes also by the same amount
        for (int currSphereCol = 0; currSphereCol < physSimFrame->interpolatedCount; currSphereCol++) {
            CustomMath_RotatePointAroundY(&physSimFrame->prevSpheres[currSphereCol].center,
                &limbsPivotPoint, yawToSkipVerlet);
        }

        // Rotate the forward and down directions of the phys object by the same amount also
        CustomMath_Vec3f_RotateByY(&physSimHistory->prevForward, yawToSkipVerlet,
            &physSimHistory->prevForward);
        CustomMath_Vec3f_RotateByY(&physSimHistory->prevDown, yawToSkipVerlet,
            &physSimHistory->prevDown);
    }

    // Only this part of the turn is simulated across substeps
    s16 remainingYaw = (s16)(yawDelta - yawToSkipVerlet);

    /********************************
     Calculate Current Frame's Target Bone Lengths
    ********************************/
	// Calculate target world space length of every bone of phys object for the current frame.
	// Each target length is based on the bone's default local offset and player's current target scale.
	// Keep note that while bone length is normally constant, the lengths would actually change if 
	// player's actor scale changes (e.g. Giant's Mask transformation phase)
    for (int j = 0; j < physSimFrame->boneCount; j++) {
        Vec3s offset = physSimFrame->physbones[j]->limb_b->default_jointPos;
        f32 x = offset.x;
        f32 y = offset.y;
        f32 z = offset.z;
        physSimFrame->targetLengths[j] = sqrtf(x * x + y * y + z * z) * targetScale;
    }

    /********************************
     Solve Verlet Integration Across Substeps (within 1 frame)
    ********************************/
	// Instead of solving the verlet integration of limbs from 1 previous frame to current frame, divide
	// the time between previous frame and current frame into substeps (this is why dt was calculated).
	// Solving the verlet integration for every substep would allow for a more gradual 
	// movement/calculation of position changes, helps reduce unwanted clipping or other behavior.
	
	// For each substep:
	// 1. Interpolate scale between previous and current frames.
	// 2. Interpolate collider positions and radii between previous and current frames.
	// 3. Interpolate the direction references of phys object.
	// 4. Update bone lengths to match current substep's interpolated scale.
	// 5. Move pinned phys limbs toward their current substep target positions (not current frame)
	// 6. Move unpinned phys limbs using Verlet Integration in substep
	// 7. Repeatedly solve bone, sideways, movement limit, and collision constraints in current substep.
	// 8. Recalculate limb velocities from corrected positions in current substep vs previous substep.

    // Split the current frame into several smaller frames 
    // Note: Final substep represents the current frame's target state.
    for (int currSubstep = 0; currSubstep < phys_substeps; currSubstep++) {
        // Calculate how far this substep is in the range between previous and current frame
		// For instance, if SUBSTEP is 4 (as in 4 substeps within a frame), then...
		// substep 0 = 25%, substep 1 = 50%, substep 2 = 75%, substep 3 = 100% 
        f32 t = (f32)(currSubstep + 1) / phys_substeps;

        /********************************
         1. Interpolate phys obj's scale
        ********************************/
		// In case there is a change in size between previous frame and current frame, interpolate the scale 
        // from the previous frame's scale toward the current frame's target scale considering the current 
        // substep (t)
        f32 substepScale = physSimHistory->prevScale + ((targetScale - physSimHistory->prevScale) * t);

        // Calculate how much the current substep's scale differs from current frame's target scale.
		// This ratio is used to scale bone lengths and sideways constraint for this substep.
        f32 scaleRatio = 1.f;
        if (targetScale > PHYS_SIM_EPSILON1) {
            scaleRatio = substepScale / targetScale;
        }

        /********************************
         2. Interpolate colliders' position based on remaining yaw
        ********************************/
		// If the yaw was greater than the specified maxYaw, chances are, there is still some yaw remaining 
        // that needs to be applied to the rotation of the overcoat. However, keep note that by this point, 
        // the rotation that we did not want the verlet integration to be applied to all phys limbs (both 
        // pinned and unpinned) has already been dealt with. At this point, we want to properly rotate the 
        // colliders and pinned phys limbs by the rest of the remaining yaw. That way, the verlet integration 
        // can be applied to the pinned phys limbs via movement of the pinned phys limbs caused by the 
        // remaining yaw.
		
		// At this stage, move each collider to a new position between the previous frame's position and 
		// the current frame's target position for this current substep (t). When doing this, both
		// remaining yaw from prior and animation-based limb position change are used.
        for (int currSphereCol = 0; currSphereCol < physSimFrame->interpolatedCount; currSphereCol++) {
            // Update colliders' world positions at current substep.
            CustomMath_InterpolatePosWithRot(&physSimFrame->prevSpheres[currSphereCol].center,
                &physSimFrame->targetSpheres[currSphereCol].center,
                &physSimFrame->prevPins[physSimFrame->rootIndex], 
                &physSimFrame->targetPins[physSimFrame->rootIndex], remainingYaw, t, 
                &physSimFrame->interpolated[currSphereCol]->center);

            // Update the colliders' radii based on their change in position.
            physSimFrame->interpolated[currSphereCol]->radius = 
                physSimFrame->prevSpheres[currSphereCol].radius +
                (physSimFrame->targetSpheres[currSphereCol].radius -
                physSimFrame->prevSpheres[currSphereCol].radius) * t;
        }

        // Update each capsule using its endpoints' current substep state.
        for (int capsuleIdx = 0; capsuleIdx < physSimFrame->capsuleCount; capsuleIdx++) {
            PhysCol_UpdateCapsule(&physSimFrame->preparedCapsules[capsuleIdx],
                physSimFrame->capsulePairs[capsuleIdx][0], physSimFrame->capsulePairs[capsuleIdx][1]);
        }

        /********************************
         3. Interpolate directional reference axes
        ********************************/
		// Set phys obj's forward and down directions (in world space) to the orientation they should have 
		// during the current substep. These directions are interpolated between the previous frame's
		// directional references and the current frame's target directional references.
        if (physSimFrame->axesReady) {
            CustomMath_SetSubstepDirAxes(physSimHistory->prevForward, physSimHistory->prevDown,
                targetForward, targetDown, t, &axes.forwardDir, &axes.leftDir, &axes.downDir);

            // These axes stay the same for every constraint iteration in this substep.
            for (int chain = 0; chain < physSimFrame->chainCount; chain++) {
                physSimFrame->outwardReady[chain] = 
                    PhysChain_GetOutwardDirection(&physSimFrame->physchains[chain], axes.forwardDir, 
                        axes.leftDir, &physSimFrame->outwardDirs[chain]);
            }
        }

        /********************************
         4. Update bone lengths based on current substep
        ********************************/
		// Set each bone's length to the properly scaled value for the current substep
        for (int j = 0; j < physSimFrame->boneCount; j++) {
            physSimFrame->physbones[j]->bone_length = physSimFrame->targetLengths[j] * scaleRatio;
        }

        /********************************
         5-6. Move pinned and unpinned phys limbs
        ********************************/
		// Update every phys limb of the overcoat for the current substep.
		// Pinned limbs are moved to their interpolated positions according to current substep.
		// Unpinned limbs are moved using Verlet Integration based on current substep's data.
        for (int i = 0; i < physSimFrame->limbCount; i++) {
            PhysLimb* currPhysLimb = physSimFrame->physlimbs[i];
            // For pinned phys limb...
            if (currPhysLimb->pinned) {
                // Move pinned phys limb to the interpolated position it should have during current substep. 
                // The root lerps normally since it's the pivot; every other pinned limb orbits around the 
                // root so large turns sweep instead of cutting through the torso.
                if (i == physSimFrame->rootIndex) {
                    CustomMath_Vec3f_Lerp(&physSimFrame->prevPins[i], &physSimFrame->targetPins[i], t,
                        &currPhysLimb->curr_pos);
                }
                else {
                    CustomMath_InterpolatePosWithRot(&physSimFrame->prevPins[i], 
                        &physSimFrame->targetPins[i], &physSimFrame->prevPins[physSimFrame->rootIndex], 
                        &physSimFrame->targetPins[physSimFrame->rootIndex], remainingYaw, t, 
                        &currPhysLimb->curr_pos);
                }
            }
            // For unpinned limbs...
            else {
                // Move unpinned limbs using Verlet integration within this substep
                Verlet_LimbUpdatePosSubstep(currPhysLimb, &physSimFrame->force, &physSimFrame->velocity, dt);
            }
        }

        /********************************
         7a. Distribute constraint iterations across substeps
        ********************************/
		// Divide total number of constraint-solving iterations for one frame across all substeps.
        int iterations = physSimFrame->iterBudget / phys_substeps;

        // Add an iteration if there is any remaining
        if (currSubstep < physSimFrame->iterBudget % phys_substeps) {
            iterations++;
        }

        // Make sure every substep gets at least one constraint-solving iteration
        if (iterations < 1) {
            iterations = 1;
        }

        /********************************
         7b. Solve sideways constraints with calculated iterations for this substep
        ********************************/
        // Repeat these corrections 'iterations' number of times for the current substep so any chains that
        // are connected sideways are constrained properly.
        for (int iteration = 0; iteration < iterations; iteration++) {

            // =========== Fix the phys bones' lengths to match its original length ==========

			// Correct every phys bone's length so that it matches the calculated respective target lengths 
            // for this substep
            for (int j = 0; j < physSimFrame->boneCount; j++) {
                PhysBone* bone = physSimFrame->physbones[j];
                // Skip phys bones where both phys limbs are pinned
                if (bone->limb_a->pinned && bone->limb_b->pinned) {
                    continue;
                }

                // Only solve bone length constraint if two phys limbs in current phys bone are far 
				// apart beyond calculated length
                if (Math_Vec3f_DistXYZ(&bone->limb_a->curr_pos, &bone->limb_b->curr_pos) >
                    PHYS_SIM_EPSILON1) {
                    Verlet_BoneConstraint(bone);
                }
            }

            // ============== Limit sideways distance of phys obj's phys limbs ==============
			
			// For each chain of phys limbs in phys obj, iterate through each phys limb in a given chain
			// and limit its horizontal distance from the next chain's respective phys limb (if such horizontal
            // connections exist for this phys obj. Otherwise, skip this.).
            for (int i = 0; i < physSimFrame->connectionCount; i++) {
                const PhysSideConnection* link = &physSimFrame->connections[i];
                PhysSim_LimitSidewaysDistance(physSimFrame->physlimbs[link->limbA], 
                    physSimFrame->physlimbs[link->limbB], link->maxDistance * targetScale * scaleRatio);
            }

            // ============ Limit the rotation of phys obj's chains of phys limbs ============
			
			// Limit the direction each upper phys obj's bone can bend relative to the player's body.
			// In other words, this applies directional constraints to the phys bones to prevent unwanted
            // physics behavior. It is the most artificial element of this physics project. 
            if (physSimFrame->axesReady) {
                for (int i = 0; i < physSimFrame->chainCount; i++) {
                    if (physSimFrame->outwardReady[i]) {
                        PhysChain_ApplyChainRotationLimits(physSimFrame->physlimbs, 
                            &physSimFrame->physchains[i], physSimFrame->outwardDirs[i], axes.downDir, 
                            physSimFrame->rotLimits);
                    }
                }
            }

            // ============= Push phys obj's unpinned phys limbs out of colliders =============
			
			// Apply collision correction to all the unpinned phys limbs. If a phys limb position is 
			// calculated to be inside a collider in this substep, push it back out.
            for (int i = 0; i < physSimFrame->limbCount; i++) {
                // Skip pinned phys limbs
                if (physSimFrame->physlimbs[i]->pinned) {
                    continue;
                }

                // Take all the colliders and correct the unpinned phys limb's position if they are inside
                // said colliders.
                PhysCol_SolveColliderGroup(physSimFrame->physlimbs[i], physSimFrame->preparedCapsules, 
                    physSimFrame->capsuleCount, axes.forwardDir, physSimFrame->exitSearchSteps);
            }

            // ======== Push midpoint of two horizontally neighboring phys limbs out of colliders ========
			
			// Check the midpoint between neighboring phys limbs in the same row from a current chain of
			// phys limbs and the next chain of phys limbs. If that midpoint is inside one of the colliders,
			// then push the midpoint area back out.
			// This is done to prevent the phys obj's two chains from clipping through the body.
            for (int i = 0; i < physSimFrame->connectionCount; i++) {
                const PhysSideConnection* link = &physSimFrame->connections[i];
                PhysCol_SolveMidpointGroup(physSimFrame->physlimbs[link->limbA], 
                    physSimFrame->physlimbs[link->limbB], physSimFrame->preparedCapsules, 
                    physSimFrame->capsuleCount, axes.forwardDir, physSimFrame->exitSearchSteps);
            }
        }

        /********************************
         7c. Re-do Collider Corrections for current substep
        ********************************/
        // One final point collision pass before deriving each limb's velocity.
        for (int currPhysLimbIdx = 0; currPhysLimbIdx < physSimFrame->limbCount; currPhysLimbIdx++) {
            if (!physSimFrame->physlimbs[currPhysLimbIdx]->pinned) {
                PhysCol_SolveColliderGroup(physSimFrame->physlimbs[currPhysLimbIdx], 
                    physSimFrame->preparedCapsules, physSimFrame->capsuleCount, axes.forwardDir, 
                    physSimFrame->exitSearchSteps);
            }
        }

        /********************************
         8. Recalculate phys limb velocities from corrected positions
        ********************************/
        // Recalculate phys limb velocities from corrected positions in current substep vs previous substep.
        for (int currPhysLimbIdx = 0; currPhysLimbIdx < physSimFrame->limbCount; currPhysLimbIdx++) {
            PhysLimb* currPhysLimb = physSimFrame->physlimbs[currPhysLimbIdx];

            // Current velocity of current substep now becomes previous velocity for next substep
            Math_Vec3f_Copy(&currPhysLimb->prev_vel, &currPhysLimb->curr_vel);

            // Calculate new velocity for the next upcoming substep.
            Math_Vec3f_Diff(&currPhysLimb->curr_pos, &currPhysLimb->prev_pos, &currPhysLimb->curr_vel);
            Math_Vec3f_Scale(&currPhysLimb->curr_vel, 1.f / dt);
        }
    }

    /********************************
     Restore current frame physics state (after all substeps)
    ********************************/
    // After all substeps are finished running, restore the exact target values for current frame.
    // Afterward, save the current frame's collider, directional references, and scale values as previous
    // frame data that will be used when interpolating for next frame.

    // Restore all colliders to their exact current frame target state then save that state as previous
    // frame collider state for when the next upcoming frame becomes the current frame.
    for (int c = 0; c < physSimFrame->interpolatedCount; c++) {
        *physSimFrame->interpolated[c] = physSimFrame->targetSpheres[c];
        physSimFrame->prevSpheres[c] = physSimFrame->targetSpheres[c];
    }

    // Restore all pinned phys limbs to their current frame's target world positions
    for (int i = 0; i < physSimFrame->limbCount; i++) {
        if (physSimFrame->physlimbs[i]->pinned) {
            physSimFrame->physlimbs[i]->curr_pos = physSimFrame->targetPins[i];
        }
    }

    // Restore every bone to its exact target length for the current frame.
    for (int j = 0; j < physSimFrame->boneCount; j++) {
        physSimFrame->physbones[j]->bone_length = physSimFrame->targetLengths[j];
    }

    // Save current frame's directional references and scale as previous frame's values for next frame
    Math_Vec3f_Copy(&physSimHistory->prevForward, &targetForward);
    Math_Vec3f_Copy(&physSimHistory->prevDown, &targetDown);
    physSimHistory->prevScale = targetScale;
    physSimHistory->prevYaw = physSimFrame->yaw;

    // Raise flag that substep are done running and previous frame's values are now fully established
    // for next frame to use for physics operations
    physSimHistory->ready = 1;
}
