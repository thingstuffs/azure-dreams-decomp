#include "dungeon/player/familiar_record.h"
#include "engine/entity.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/object_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/item/message.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "shared/game_state.h"

struct DungeonItemEntry;
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"

/* ActorRecord.action_phase of the removal of an actor. */
enum ActorRemovalPhase {
    ACTOR_REMOVAL_WAIT = 0, /* wait until no other action runs (a split body does not wait) */
    ACTOR_REMOVAL_BEGIN = 3, /* start to fade; a familiar from the town gets the teleport effect and goes to STORE */
    ACTOR_REMOVAL_FADE = 4, /* fade and shrink for 16 ticks (off screen go on at once), then remove the actor
 * (a summoned or egg-bomb monster gets a message) */
    ACTOR_REMOVAL_STORE = 0x10, /* write the familiar back to its town slot, clear its item and remove it */
};

/* Advance actor removal, updating its visual effects and clearing its references. */
s32 advance_actor_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *familiar;
    s32 tile_mask;
    s16 store_familiar_slot;
    s32 fade_familiar_slot;
    s32 store_record_index;
    s32 fade_record_index;
    u8 *text_cursor;
    s32 property_flags;
    void *message_start;
    u8 removal_phase;
    u8 town_monster_slot;
    u8 tile_x;
    u8 tile_y;
    s16 town_slot;
    TownSlotSnapshot *town_monsters;
    s32 state_flags;
    u8 *removed_message;
    u8 *text_end;
    s32 was_party_member;

    property_flags = actor->creature.property_flags;
    if (property_flags & ACTOR_STAND_IN) {
        actor->creature.property_flags = property_flags | ACTOR_LEAVE_AFTER_FADE;
        begin_actor_fade_out(body, position, sprite, actor);
        return 0;
    }

    removal_phase = body->action_phase;
    switch (removal_phase) {
    case ACTOR_REMOVAL_WAIT:
        if (actor->creature.town_monster_slot != TOWN_MONSTER_SPLIT_BODY) {
            if (has_active_actor_or_pending_action(actor) != 0) {
                break;
            }
        } else {
            dungeon_player_actor->pending_item_action = NULL;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase = ACTOR_REMOVAL_BEGIN;
        break;

    case ACTOR_REMOVAL_BEGIN:
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            clear_player_linked_action_flags();
        }
        if (actor->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
            create_orbiting_teleport_effect(actor, teleport_hue_by_class[get_entity_class(actor)],
                                            actor == dungeon_player_actor->actor.tail.player.familiars[COLLAR_SLOT_RED],
                                            TELEPORT_RISE_AWAY);
            body->action_timer = 0;
            body->action_phase = ACTOR_REMOVAL_STORE;
            break;
        }
        if (sprite->clut == 0) {
            sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        }
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_timer = 16;
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        body->action_phase++;
        break;

    case ACTOR_REMOVAL_FADE:
        sprite->color.c.r -=
            sprite->color.c.r / body->action_timer;
        sprite->color.c.g -=
            sprite->color.c.g / body->action_timer;
        sprite->color.c.b -=
            sprite->color.c.b / body->action_timer;
        sprite->scale_x += (ONE / 4 - sprite->scale_x) / body->action_timer;
        sprite->scale_y += (ONE / 4 - sprite->scale_y) / body->action_timer;
        body->action_timer--;
        if ((body->action_timer > 0) &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return 0;
        }
        message_start = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
        town_monster_slot = actor->creature.town_monster_slot;
        if (town_monster_slot == TOWN_MONSTER_NONE) {
            text_end = append_entity_display_text(actor, text_cursor);
            removed_message = summoned_creature_removed_message;
            clear_byte_and_advance(expand_text_control_codes(removed_message, text_end));
            display_text_with_fullwidth_adjustment(message_start);
        } else if (town_monster_slot == TOWN_MONSTER_EGG_BOMB) {
            text_end = append_entity_display_text(actor, text_cursor);
            removed_message = egg_bomb_monster_removed_message;
            clear_byte_and_advance(expand_text_control_codes(removed_message, text_end));
            display_text_with_fullwidth_adjustment(message_start);
        } else {
            pending_marked_actor_count--;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        mark_linked_manoevas_to_leave(actor);
        fade_familiar_slot = find_player_familiar_slot(actor);
        if (fade_familiar_slot >= 0) {

            dungeon_player_actor->actor.tail.player.familiars[fade_familiar_slot] = NULL;
            dungeon_player_actor->familiar_items[fade_familiar_slot] = NULL;
        }
        if (dungeon_player_actor->pending_item_action != NULL) {
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            fade_record_index =
                dungeon_player_actor->pending_item_action->flags & FAMILIAR_RECORD_MASK;
            familiar = familiar_record_slots[fade_record_index];
            familiar->creature.species = 0;
            familiar_record_storage[fade_record_index].species = 0;
            familiar_record_slots[fade_record_index] = NULL;
            clear_item_slot(dungeon_player_actor->pending_item_action);
        } else {
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_SUMMONED);
        }
        if (get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            state_flags = actor->creature.state_flags;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            /* BUG: freeing a lifted familiar clears Koh's occupancy here. ACTOR_REMOVAL_BEGIN drops the carried flag,
             * but the cached sprite tile still names Koh's tile. Preserve Koh's occupancy at removal. Found and
             * documented by the Azure Dreams community (adrando.com/guide/bugs.html). */
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        if (g_dungeon_status.active_actor == actor) {
            g_dungeon_status.active_actor = NULL;
        }
        return 0;

    case ACTOR_REMOVAL_STORE:
        actor->creature.property_flags = property_flags | ACTOR_PARTY_MEMBER;
        was_party_member = property_flags & ACTOR_PARTY_MEMBER;
        display_message_after_actor_name(actor, dungeon_actor_returned_to_town_tail_message);
        if (was_party_member == 0) {
            actor->creature.property_flags &= ~ACTOR_PARTY_MEMBER;
        }
        mark_linked_manoevas_to_leave(actor);
        town_slot = actor->creature.town_monster_slot;
        actor->creature.taken_from_hut = 0;
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            actor->creature.species = actor->tail.scratch.frog.saved_species;
        }
        town_monsters = GAME_STATE->town_monsters;
        build_entity_slot_snapshot(&town_monsters[town_slot], actor);
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        store_familiar_slot = find_player_familiar_slot(actor);
        if (store_familiar_slot >= 0) {

            dungeon_player_actor->actor.tail.player.familiars[store_familiar_slot] = NULL;
            dungeon_player_actor->familiar_items[store_familiar_slot] = NULL;
        }
        store_record_index =
            dungeon_player_actor->pending_item_action->flags & FAMILIAR_RECORD_MASK;
        familiar = familiar_record_slots[store_record_index];
        familiar->creature.species = 0;
        familiar_record_storage[store_record_index].species = 0;
        familiar_record_slots[store_record_index] = NULL;
        clear_item_slot(dungeon_player_actor->pending_item_action);
        if (get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            state_flags = actor->creature.state_flags;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            /*
             * BUG: freeing a lifted familiar clears Koh's occupancy here. ACTOR_REMOVAL_BEGIN drops the carried flag, but
             * the cached sprite tile still names Koh's tile; the departure effect changes world position without
             * moving that tile. Preserve Koh's occupancy at removal. Found and documented by the Azure Dreams
             * community (adrando.com/guide/bugs.html).
             */
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
    return 0;
}
