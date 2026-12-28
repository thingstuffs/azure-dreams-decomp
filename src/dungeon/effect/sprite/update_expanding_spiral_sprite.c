#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"



/* Moves a sprite out in a widening spiral while it darkens, restarting its animation when it ends. */
void update_expanding_spiral_sprite(ExpandingSpiralBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 angle;
    GameWork *angle_table;

    body->owner->child_updates++;
    sprite->color.word += 0xFFF7F7F8;

    angle = body->angle + body->angle_step;
    angle_table = &g_game_work;
    body->angle = angle;
    body->angle = angle % ANGLE_FULL_TURN;
    body->radius += 4;

    position->x.w.i = body->center_x +
        (((rsin(body->angle) >> 4) *
          body->radius) >> 8);
    position->y.w.i = body->center_y +
        (((rcos(body->angle) >> 4) *
          body->radius) >> 8);
    sprite->angle_z =
        (0 - ((rcos(body->angle - angle_table->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
    }
}
