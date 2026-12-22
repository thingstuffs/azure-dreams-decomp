#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates movement, directional animation, and action completion. */
void update_movement_and_directional_animation(ActorRecord *body, ObjectPosition *motion,
                                                SpriteFrameState *sprite, ActorRecord *entity) {
    u16 direction_info;
    s32 move_ticks;
    s32 tile_x;
    s32 pixel_offset;
    s32 pixel_y;
    s32 entity_flags;
    u16 status_flags;
    void *current_anims;
    u8 *anims;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= 8;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->action_count = 5;
        body->action_work.height = 0;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value = (s32) (body->height_offset.value - body->action_work.height);
        if (move_ticks != 0) {
            tile_x = sprite->tile_x << 6;
            pixel_offset = motion->x.w.i - 0x20;
            motion->velocity_x.v = ((s32) ((tile_x - pixel_offset) << 0x10) / move_ticks);
            pixel_y = motion->y.w.i - 0x20;
            motion->velocity_y.v = ((s32) (((sprite->tile_y << 6) - pixel_y)
                << 0x10) / (s16) body->action_count);
            body->action_work.height = (s32) ((0 - rsin(body->action_count * 0x199))
                << 0xA);
        }
        body->height_offset.value = (s32) (body->height_offset.value + body->action_work.height);
        body->action_count--;
        if ((s16)body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= 0xFFF7;
            entity->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (entity->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= 0xFFF7;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    case ACTOR_HOP_RECOVER:
        if (body->tail.scratch.ghosh.phase == 0) {
            current_anims = sprite->frameTable;
            anims = ghosh_frame_set_3;
            if (current_anims != anims) {
                sprite->frameTable = anims;
                select_sprite_entry(sprite, anims[VIEW_DIRECTION(entity->facing)], 0);
            }
        } else {
            current_anims = sprite->frameTable;
            anims = ghosh_frame_set_4;
            if (current_anims != anims) {
                sprite->frameTable = anims;
                select_sprite_entry(sprite, anims[VIEW_DIRECTION(entity->facing)], 0);
            }
        }
        break;
    }

    body->action_timer--;
    if ((s16)body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_status_timers(entity);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PLAYER_SIDE) {
            status_flags = entity->action_flags;
            if (status_flags & ACTOR_ACTION_PENDING) {
                entity->action_flags = status_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(entity_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (entity_flags & ACTOR_PLAYER_AWARE) {
                    entity->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_info);
                }
            }
        }
        if (check_actor_floor_trap(sprite, entity) > 0) {
            body->action_callback.handler = ghosh_action_resume_address;
            on_actor_status_updated(entity);
        }
    }
}

