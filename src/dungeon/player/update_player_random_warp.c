#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "shared/actor_status_flags.h"

extern u8 D_800DCF58[9];

/* Updates a spinning movement sequence and restores the actor's original rotation. */
void update_player_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case 0:
        actor->movement_facing = actor->facing & 0xFFF;
        actor->flags1C &= 0xFFFEFFFF;
        body->action_phase++;
    /* fallthrough */
    case 1:
        actor->facing += 0x200;
        position->velocity_z.v += -0x10000;
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }
        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        actor->ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            (D_800DCF58[0] = 1, -0x400));
        body->height_offset.parts.high = -0x200;
        body->action_timer = 0x10;
        body->action_state_flags &= 0xFFF7;
        body->action_phase++;
        return;
    case 2:
        actor->facing += 0x200;
        if (body->action_work.player.input_flags & 0x10) {
            body->action_timer = 0x20;
            body->action_phase++;
        }
        return;
    case 3:
        actor->facing += 0x200;
        if ((actor->facing & 0xFFF) != (actor->movement_facing & 0xFFF)) {
            return;
        }
        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->facing = actor->movement_facing;
        actor->flags1C &=
            0xFFFEFFFF;
        restore_player_control_callback(body, actor);

        return;
    default:
        return;
    }
}
