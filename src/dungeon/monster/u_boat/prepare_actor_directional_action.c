#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/status.h"

struct ObjectPosition;
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/player/object.h"

typedef struct S_801717D0_3 {
    u8 pad_00[0x98];
    s32 unk_98;
    u8 pad_9C[0xA];
    u16 unk_A6;
} S_801717D0_3;   /* player in prepare_actor_directional_action */

/* Prepares an entity action, updates its directional animation, and advances the counter. */
void prepare_actor_directional_action(ActorRecord *entity, ObjectPosition *action_param, SpriteFrameState *action_sprite, u8 *frame_table, ActorActionHandler fallback_handler)
{
    ActorRecord *self;
    S_801717D0_3 *player;
    DefEntry *action_table;
    DefEntry *action_entry;
    u16 *action_flags;
    s32 action_word;
    u16 counter;
    s32 special_action;
    s32 selection_index;
    s32 entry_index;
    s32 state_flags;

    special_action = 0;
    self = entity;
    self->movement_queue_state &= 0x7F;

    if ((self->flags1C & ACTOR_PLAYER_SIDE) && (((s16)self->action_flags & 0x3FFF) >= 5)) {
        special_action = 1;
        if ((unsigned short)dungeon_actor_ring_anchor->unk_A4.halves.high == 2) {
            counter = g_dungeon_status.activity_counts.parts.pending_action_count;
            counter--;
            g_dungeon_status.activity_counts.parts.pending_action_count = counter;
        }

        player = ((S_801717D0_3 *)dungeon_actor_ring_anchor);
        if ((player->unk_98 & 0x3000) == 0x2000 &&
            player->unk_A6 != special_action) {
            player->unk_A6 = special_action;
            /* BYTES: The actor and halfword views both change the flags update (bytes-20261220-661, bytes-20261220-662). */
            *(u16 *)&player->unk_98 |= 0x1000;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        } else {
            advance_status_timers(self);
            self->pending_turn_updates--;
            entity->unk_8C.handler = fallback_handler;
            return;
        }
    } else {
        if (g_dungeon_status.flags & 8) {
            return;
        }
        if ((try_claim_dungeon_action_slot(self) << 16) != 0) {
            return;
        }

        select_nearby_target_and_initialize_slot(NODE_HEADER(self), action_param, 8, 0x300);
        if ((try_claim_dungeon_action_slot(self) << 16) != 0) {
            return;
        }
    }
    if (special_action == 0) {
        if (self->flags1C & ACTOR_CONFUSED) {
            state_flags = self->flags14;
            if (!(state_flags & 0x80000000)) {
                state_flags |= 0x80000000;
                self->flags14 = state_flags;
                self->facing = (u16)self->facing + ((generate_random_value() & 7) << 9);
            }
        }

        action_flags = &self->action_flags;
        if (!(*action_flags & 0x4000)) {
            action_word = *action_flags;
            selection_index = action_word & 0x3FFF;
            entry_index = selection_index - 1;
            action_table = item_action_definitions;
            entry_index = self->abilities[entry_index].id;
            action_entry = &action_table[entry_index];
            if (action_entry->kind == 2) {
                self->target =
                    scan_actor_along_heading(self,
                                  action_sprite->tile_x,
                                  action_sprite->tile_y,
                                  self->facing,
                                  action_entry->range);
            }
        }
        entity->action_id = 0x12;
    } else {
        entity->action_id = 0x12;
    }

    entity->action_phase = 0;
    entity->unk_8C.handler = 0;

    if (frame_table != 0) {
        (action_sprite->frameTable) = frame_table;
        selection_index = (g_game_work.view.camera_rotation.parts.viewAngle + self->facing + 0x100) >> 9;
        select_sprite_entry(action_sprite, frame_table[selection_index & 7], 0);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count++;

    return;
}
