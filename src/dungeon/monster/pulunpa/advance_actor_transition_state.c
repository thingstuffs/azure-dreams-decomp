#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/item/decrement_monster_entry_count_api.h"

extern void store_recalled_familiar(void *, void *, void *, ActorRecord *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"

/* Advances the actor transition state and updates shared actor data and tile flags. */
void advance_actor_transition_state(ActorRecord *owner, ObjectPosition *unused, SpriteFrameState *entry_data, ActorRecord *work) {
    register s32 state = owner->action_phase;
    register ActorRecord *actor = work->target;
    s16 type_check;

    switch (state) {
    case 0:
        {
            type_check = 3;
            if ((entry_data->frame_index == type_check) &&
                (entry_data->flags & 0x1000)) {
                play_sound_if_enabled(0x808);
            }
            if (entry_data->flags & 0xE000) {
                owner->action_phase++;
                return;
            }
            return;
        }

    case 1:
        {
            ActorRecord *saved_actor;
            ActorRecord *actor_map;
            u16 saved_index;
            u8 actor_index;
            ObjectPosition *primary_table;
            SpriteFrameState *secondary_table;

            saved_index = dungeon_actor_ring_anchor->unk_8A;
            saved_actor = dungeon_actor_ring_anchor->target;
            actor_index = find_linked_object_slot_index(actor);
            primary_table = &view_reference_entity;
            secondary_table = &reference_tile_object;
            actor_map = dungeon_actor_ring_anchor;
            ((u8 *)&owner->unk_A8)[1] = actor_index;
            actor_map->unk_8A = actor_index;
            dungeon_actor_ring_anchor->target = actor;
            store_recalled_familiar(dungeon_actor_ring_anchor, primary_table, secondary_table, dungeon_actor_ring_anchor);
            dungeon_actor_ring_anchor->target = saved_actor;
            dungeon_actor_ring_anchor->unk_8A = saved_index;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }

        owner->action_phase++;
        return;

    case 2:
        {
            u8 *map;
            SpriteFrameState *tile;
            u8 x;
            u8 y;
            s32 tile_mask;

            if (!(actor->flags1C & 0x00800000)) {
                return;
            }

            map = ((u8 *)dungeon_actor_ring_anchor);
            *(u32 *)(map + 0xAC + ((u8 *)&owner->unk_A8)[1] * 4) = 0;
            *(u32 *)(map + 0xD0 + ((u8 *)&owner->unk_A8)[1] * 4) = 0;
            decrement_monster_entry_count(actor->species, 3);
            tile = NODE_HEADER(actor)->sprite;
            x = tile->tile_x;
            y = tile->tile_y;
            tile_mask = (actor->flags1C & 0x2000) ? 0x300 : 0x3000;
            update_map_cell_flags_with_item_limit(x, y, tile_mask);
            unlink_entity_node((struct EntityLinkNode *)actor);
            NODE_HEADER(actor)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            {
                u8 *actor_slot;

                actor_slot = ((PlayerRecord *)dungeon_actor_ring_anchor)->familiar_slot_state;
                actor_slot[((u8 *)&owner->unk_A8)[1]] = state;
            }
            *(u8 *)&owner->unk_A8 = ((u8 *)&owner->unk_A8)[1] + 1;
            owner->action_phase++;
            return;
        }

    case 3:
        {
            register SpriteFrameState *entry = entry_data;

            spend_actor_mp(work, 0x800);
            work->flags1C |= ACTOR_PLAYER_SIDE;
            update_map_cell_flags_with_item_limit(entry->tile_x, entry->tile_y, 0x3000);
            cycle_map_cell_flags(entry->tile_x, entry->tile_y, 0x300);
            work->ai_mode = state;
            display_record_name_message(work->target);
            work->action_flags &= 0x7FFF;
            owner->unk_8C.address = pulunpa_variant_action_address;
            advance_status_timers(work);
            work->pending_turn_updates--;
        }

        return;
    }
}
