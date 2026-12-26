#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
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

#include "dungeon/player.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"


#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/tile.h"

/* Advances the actor transition state and updates shared actor data and tile flags. */
void advance_actor_transition_state(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *work) {
    s32 state = body->action_phase;
    ActorRecord *actor = work->target;
    s16 type_check;
    ActorRecord *saved_actor;
    ActorRecord *actor_map;
    u16 saved_index;
    u8 actor_index;
    ObjectPosition *primary_table;
    SpriteFrameState *secondary_table;
    SpriteFrameState *entry;

    switch (state) {
    case 0:
        {
            type_check = 3;
            if ((sprite->frame_index == type_check) &&
                (sprite->flags & SPRITE_ANIM_STEPPED)) {
                play_sound_if_enabled(0x808);
            }
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                body->action_phase++;
                return;
            }
            return;
        }

    case 1:
        saved_index = dungeon_actor_ring_anchor->action_param;
        saved_actor = dungeon_actor_ring_anchor->target;
        actor_index = find_linked_object_slot_index(actor);
        primary_table = &view_reference_entity;
        secondary_table = &reference_tile_object;
        actor_map = dungeon_actor_ring_anchor;
        body->tail.scratch.pulunpa.slot = actor_index;
        actor_map->action_param = actor_index;
        dungeon_actor_ring_anchor->target = actor;
        store_recalled_familiar((PlayerRecord *)dungeon_actor_ring_anchor, primary_table, secondary_table, dungeon_actor_ring_anchor);
        dungeon_actor_ring_anchor->target = saved_actor;
        dungeon_actor_ring_anchor->action_param = saved_index;
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        body->action_phase++;
        return;

    case 2:
        {
            u8 *actor_slot;
            SpriteFrameState *tile;
            u8 x;
            u8 y;
            s32 tile_mask;

            if (!(actor->flags1C & ACTOR_SHRINK_DONE)) {
                return;
            }

            dungeon_actor_ring_anchor->tail.player.familiars[body->tail.scratch.pulunpa.slot] = 0;
            ((PlayerRecord *)dungeon_actor_ring_anchor)->familiar_items[body->tail.scratch.pulunpa.slot] = 0;
            decrement_monster_entry_count(actor->species, MONSTER_SLOT_FAMILIAR);
            tile = NODE_HEADER(actor)->sprite;
            x = tile->tile_x;
            y = tile->tile_y;
            tile_mask = (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK;
            update_map_cell_flags_with_item_limit(x, y, tile_mask);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);

            actor_slot = ((PlayerRecord *)dungeon_actor_ring_anchor)->familiar_slot_state;
            actor_slot[body->tail.scratch.pulunpa.slot] = 2;
            body->tail.scratch.pulunpa.recalled_slot_plus_one = body->tail.scratch.pulunpa.slot + 1;
            body->action_phase++;
            return;
        }

    case 3:
        entry = sprite;

        spend_actor_mp(work, MP_POINTS(8));
        work->flags1C |= ACTOR_PLAYER_SIDE;
        update_map_cell_flags_with_item_limit(entry->tile_x, entry->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
        cycle_map_cell_flags(entry->tile_x, entry->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        work->ai_mode = FAMILIAR_FOLLOWS;
        display_record_name_message(work->target);
        work->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_pulunpa_behavior;
        advance_status_timers(work);
        work->pending_turn_updates--;

        return;
    }
}
