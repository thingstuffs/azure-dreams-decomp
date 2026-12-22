#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"



/* Advance an expanding spiral effect and update its sprite. */
void update_expanding_spiral_sprite(ExpandingSpiralBody *state, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 angle;
    GameWork *angle_table;
    SpiralEffectController *owner;

    owner = state->owner;
    owner->active++;
    sprite->color.word = sprite->color.word + 0xFFF7F7F8;

    angle = state->angle + state->angle_step;
    angle_table = &g_game_work;
    state->angle = angle;
    state->angle = angle % 0x1000;
    state->radius = state->radius + 4;

    position->x.w.i = state->center_x +
        (((rsin(state->angle) >> 4) *
          state->radius) >> 8);
    position->y.w.i = state->center_y +
        (((rcos(state->angle) >> 4) *
          state->radius) >> 8);
    sprite->angle_z =
        (s32)(0 - ((rcos(state->angle - angle_table->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
    }
}
