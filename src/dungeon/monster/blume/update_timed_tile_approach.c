#include "dungeon/monster/blume.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"
#include "sdk/libgte.h"

typedef struct {
    u8 pad00[0x8C];
    void *field8C;
    s32 position90;
    u8 pad94[2];
    s16 countdown96;
    u16 flags98;
    u8 pad9A;
    u8 state9B;
    u8 pad9C[2];
    s16 timer9E;
    s32 velocityA0;
} State;

typedef struct {
    u8 pad00[2];
    s16 x2;
    u8 pad04[2];
    s16 y6;
    u8 pad08[4];
    s32 dxC;
    s32 dy10;
    s32 dz14;
} Motion;

typedef struct {
    u8 pad00[0x14];
    u16 flags14;
    u8 pad16[0xE];
    u8 x24;
    u8 y25;
    u8 pad26[6];
    u8 *table2C;
} Actor;

typedef struct {
    u8 pad00[0x1C];
    u32 flags1C;
    u8 pad20[0xA];
    s16 direction2A;
    u8 pad2C[0x1A];
    u16 action_flags;
} Entity;

extern u8 blume_action_resume_address[];
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

struct SpriteFrameState;
extern void spend_actor_mp(Entity *, s32);


/*
 * Moves Blume to its target tile over a timed arc and, when the action timer expires, spends its
 * MP, updates its facing and checks for a floor trap.
 */
void update_timed_tile_approach(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, Entity *entity)
{
    s32 direction_work[2];
    s32 facing_index;
    u8 phase;
    u32 entity_flags;

    phase = body->action_phase;
    switch (phase) {
    case 0:
        if ((sprite->flags & 0x6000) == 0) {
            break;
        }
        sprite->frameTable = (u32)blume_hop_direction_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->direction2A + 0x100) >> 9;
        select_sprite_entry(sprite, blume_hop_direction_frames[facing_index & 7], 0);
        body->action_state_flags |= 8;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->unk_9E = 5;
        body->unk_A0.value = 0;
        body->action_phase++;
                /* fallthrough */
    case 1:
        body->unk_90.value -= body->unk_A0.value;
        if (body->unk_9E != 0) {
            s32 target_x;
            s32 x_origin;
            s32 x_velocity;
            s32 y_origin;

            target_x = sprite->tile_x << 6;
            x_origin = motion->x.w.i - 0x20;
            x_velocity = ((target_x - x_origin) << 16) /
                         body->unk_9E;
            y_origin = motion->y.w.i - 0x20;
            motion->velocity_x.v = x_velocity;
            motion->velocity_y.v = (((sprite->tile_y << 6) - y_origin) << 16) /
                         body->unk_9E;
            body->unk_A0.value = -rsin(body->unk_9E * 0x199) << 9;
        }
        body->unk_90.value += body->unk_A0.value;
        body->unk_9E--;
        if (body->unk_9E < 0) {
            body->action_state_flags &= 0xFFF7;
            body->unk_90.value = 0;
            entity->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                /* fallthrough */
    case 2:
        if ((entity->flags1C & ACTOR_GROUNDED) == 0) {
            break;
        }
        body->action_state_flags &= 0xFFF7;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        sprite->frameTable = (u32)blume_landing_direction_frames;
        facing_index = (g_game_work.view.camera_rotation.parts.viewAngle + entity->direction2A + 0x100) >> 9;
        select_sprite_entry(sprite, blume_landing_direction_frames[facing_index & 7], 0);
        body->action_phase = 3;
        break;
    default:
        break;
    }

end_state:
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(entity, 4);
    advance_status_timers(entity);

    {

        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count -= 1;
        }
    }

    entity_flags = entity->flags1C;
    if ((entity_flags & 0x2000) != 0) {
        if ((entity->action_flags & 0x8000) != 0) {
            entity->action_flags &= 0x7FFF;
        }
    } else if ((entity_flags & 0x410) == 0) {
        if ((entity_flags & 0x20000) != 0) {
            entity->direction2A = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y, reference_tile_object.tile_position.parts.tile_x,
                reference_tile_object.tile_position.parts.tile_y, direction_work);
        }
    }

    if ((check_actor_floor_trap(sprite, entity) << 16) > 0) {
        body->unk_8C.address = blume_action_resume_address;
        on_actor_status_updated(entity);
    }
}
