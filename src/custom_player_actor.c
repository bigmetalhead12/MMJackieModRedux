/*
========================================================================

Jackie Playermodel Redux

by BigMetalHead12

2026

DESC:
    Help with drawing custom actor associated with player

========================================================================
*/

#include "custom_player_actor.h"


/***********************************************************************

	Custom player actor helper functions

***********************************************************************/

/**
 * @brief Draw a custom actor's opaque flex skeleton with the player's visual effects.
 *
 * Apply the custom actor's world position, shape rotation, and scale, then draw its skeleton using the 
 * current joint table. Apply the player's hit or jinx effect to the attachment and restore the scene 
 * fog afterward when the effect is active.
 *
 * @param play       Current play state
 * @param player     Player whose visual effects the attachment should inherit
 * @param actor      Custom actor whose position, rotation, and scale place the skeleton
 * @param skelAnime  Custom actor's initialized skeleton animation and joint table
 */
void CustomPlayerActor_DrawFlexOpa(PlayState* play, Player* player, Actor* actor,
    SkelAnime* skelAnime) {
    OPEN_DISPS(play->state.gfxCtx);

    // Place the attachment at its current world position and orientation.
    Matrix_SetTranslateRotateYXZ(actor->world.pos.x, actor->world.pos.y, actor->world.pos.z, 
        &actor->shape.rot);
    Matrix_Scale(actor->scale.x, actor->scale.y, actor->scale.z, MTXMODE_APPLY);

    // Draw the current skeleton pose with the same hit or jinx effect as the player.
    Gfx_SetupDL25_Opa(play->state.gfxCtx);

    // Draw blinking effect of ponytail when player gets hit or jinxed
    func_80122868(play, player);

    SkelAnime_DrawFlexOpa(
        play,
        skelAnime->skeleton,
        skelAnime->jointTable,
        skelAnime->dListCount,
        NULL,
        NULL,
        actor
    );

    // Restore the scene fog before the game draws other actors.
    if (player->invincibilityTimer > 0 || gSaveContext.jinxTimer != 0) {
        POLY_OPA_DISP = Play_SetFog(play, POLY_OPA_DISP);
    }

    CLOSE_DISPS(play->state.gfxCtx);
}