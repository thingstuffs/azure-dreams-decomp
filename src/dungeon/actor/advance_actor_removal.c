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
#include "m2c_compat.h"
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

struct Entity;



/* ActorRecord.action_phase of the removal of an actor. */
enum ActorRemovalPhase {
    ACTOR_REMOVAL_WAIT = 0, /* wait until no other action runs (a split body does not wait) */
    ACTOR_REMOVAL_BEGIN = 3, /* start to fade; a familiar from the town gets the teleport effect and goes to STORE */
    ACTOR_REMOVAL_FADE = 4, /* fade and shrink for 16 ticks (off screen go on at once), then show the message and remove the actor */
    ACTOR_REMOVAL_STORE = 0x10, /* write the familiar back to its town slot, clear its item and remove it */
};

/* Advance actor removal, updating its visual effects and clearing its references. */
s32 advance_actor_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *visual, ActorRecord *actor) {
    ActorRecord *familiar;
    s32 effect_flags;
    s16 actor_slot16;
    s32 actor_slot4;
    s32 object_id16;
    s32 object_id4;
    void *event_arg;
    s32 actor_flags;
    void *event_source;
    u16 scale_x;
    u16 scale_y;
    s32 actor_type;
    u8 state_or_type;
    u8 effect_x;
    u8 effect_y;
    s16 template_index;
    TownSlotSnapshot *template_base;
    PlayerRecord *globals4;
    PlayerRecord *globals16;
    s32 *update_flags;
    void *state4_owner;
    s32 effect_actor_flags;
    void *state4_event;
    void *state4_result;
    s32 flags_mask;

    actor_flags = actor->creature.property_flags;
    if (actor_flags & ACTOR_STAND_IN) {
        actor->creature.property_flags = actor_flags | ACTOR_LEAVE_AFTER_FADE;
        begin_actor_fade_out(body, position, visual, actor);
        return 0;
    }

    state_or_type = body->action_phase;
    switch (state_or_type) {
    case ACTOR_REMOVAL_WAIT:
    {

        if (actor->creature.town_monster_slot != TOWN_MONSTER_SPLIT_BODY) {
            if (has_active_actor_or_pending_action(actor) != 0) {
                break;
            }
        } else {
            ((PlayerRecord *)dungeon_player_actor)->pending_item_action = 0;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase = ACTOR_REMOVAL_BEGIN;
        break;
    }

    case ACTOR_REMOVAL_BEGIN:
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            clear_player_linked_action_flags();
        }
        if (actor->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
            create_orbiting_teleport_effect(actor, teleport_hue_by_class[get_entity_class(actor)],
                actor == dungeon_player_actor->tail.player.familiars[0], 2);
            body->action_timer = 0;
            body->action_phase = ACTOR_REMOVAL_STORE;
            break;
        }
        if (visual->clut == 0) {
            visual->clut = -CLUT_ROWS(2);
        }
        visual->tpage_abr = BLEND_ADD;
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_timer = 0x10;
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        body->action_phase++;
        break;

    case ACTOR_REMOVAL_FADE:
        visual->color.c.r -=
            visual->color.c.r / body->action_timer;
        visual->color.c.g -=
            visual->color.c.g / body->action_timer;
        visual->color.c.b -=
            visual->color.c.b / body->action_timer;
        scale_x = visual->scale_x;
        visual->scale_x = scale_x +
            ((0x400 - scale_x) / body->action_timer);
        scale_y = visual->scale_y;
        visual->scale_y = scale_y +
            ((0x400 - scale_y) / body->action_timer);
        body->action_timer--;
        if ((body->action_timer > 0) &&
            !(visual->flags & SPRITE_OFFSCREEN)) {
            return 0;
        }
        event_source = get_unused_text_buffer();
        event_arg = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, event_source);
        state_or_type = actor->creature.town_monster_slot;
        if (state_or_type == TOWN_MONSTER_NONE) {
            state4_result = append_entity_display_text(actor, event_arg);
            state4_event = summoned_creature_removed_message;
            clear_byte_and_advance(expand_text_control_codes(state4_event, state4_result));
            display_text_with_fullwidth_adjustment(event_source);
        } else if (state_or_type == TOWN_MONSTER_EGG_BOMB) {
            state4_result = append_entity_display_text(actor, event_arg);
            state4_event = egg_bomb_monster_removed_message;
            clear_byte_and_advance(expand_text_control_codes(state4_event, state4_result));
            display_text_with_fullwidth_adjustment(event_source);
        } else {
            pending_marked_actor_count--;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        mark_linked_manoevas_to_leave(actor);
        actor_slot4 = find_player_familiar_slot(actor);
        if (actor_slot4 >= 0) {

            dungeon_player_actor->tail.player.familiars[actor_slot4] = 0;
            ((PlayerRecord *)dungeon_player_actor)->familiar_items[actor_slot4] = 0;
        }
        if (((PlayerRecord *)dungeon_player_actor)->pending_item_action != NULL) {
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            object_id4 =
                ((PlayerRecord *)dungeon_player_actor)->pending_item_action->flags & FAMILIAR_RECORD_MASK;
            familiar = familiar_record_slots[object_id4];
            familiar->creature.species = 0;
            familiar_record_storage[object_id4].species = 0;
            globals4 = (PlayerRecord *)dungeon_player_actor;
            familiar_record_slots[object_id4] = NULL;
            clear_item_slot(globals4->pending_item_action);
        } else {
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_SUMMONED);
        }
        if (get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            effect_actor_flags = actor->creature.state_flags;
            effect_x = visual->tile_x;
            effect_y = visual->tile_y;
            effect_flags = TILE_OTHER_SIDE_COUNT_MASK;
            if (effect_actor_flags & ACTOR_PLAYER_SIDE) {
                effect_flags = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            /* BUG: freeing a lifted familiar clears Koh's occupancy here. ACTOR_REMOVAL_BEGIN drops the carried flag,
             * but the cached sprite tile still names Koh's tile. Preserve Koh's occupancy at removal. Found and
             * documented by the Azure Dreams community (adrando.com/guide/bugs.html). */
            update_map_cell_flags_with_item_limit(effect_x, effect_y, effect_flags);
        }
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        state4_owner = g_dungeon_status.active_actor; g_dungeon_status.activity_counts.parts.pending_action_count--;
        if (state4_owner == actor) {
            g_dungeon_status.active_actor = 0;
            return 0;
        }
        return 0;

    case ACTOR_REMOVAL_STORE:
        actor->creature.property_flags = actor_flags | ACTOR_PARTY_MEMBER;
        flags_mask = actor_flags & ACTOR_PARTY_MEMBER;
        display_message_after_actor_name(actor, dungeon_actor_returned_to_town_tail_message);
        if (flags_mask == 0) {
            actor->creature.property_flags &= ~ACTOR_PARTY_MEMBER;
        }
        mark_linked_manoevas_to_leave(actor);
        actor_type = actor->creature.town_monster_slot;
        actor->creature.taken_from_hut = 0;
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            actor->creature.species = actor->tail.scratch.common.unk_A8;
        }
        template_base = GAME_STATE->town_monsters;
        template_index = actor_type;
        build_entity_slot_snapshot(&template_base[template_index], actor);
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        actor_slot16 = find_player_familiar_slot(actor);
        if (actor_slot16 >= 0) {

            dungeon_player_actor->tail.player.familiars[actor_slot16] = 0;
            ((PlayerRecord *)dungeon_player_actor)->familiar_items[actor_slot16] = 0;
        }
        object_id16 =
            ((PlayerRecord *)dungeon_player_actor)->pending_item_action->flags & FAMILIAR_RECORD_MASK;
        familiar = familiar_record_slots[object_id16];
        familiar->creature.species = 0;
        familiar_record_storage[object_id16].species = 0;
        globals16 = (PlayerRecord *)dungeon_player_actor;
        familiar_record_slots[object_id16] = NULL;
        clear_item_slot(globals16->pending_item_action);
        if (get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            effect_actor_flags = actor->creature.state_flags;
            effect_x = visual->tile_x;
            effect_y = visual->tile_y;
            effect_flags = 0x3000;
            if (effect_actor_flags & ACTOR_PLAYER_SIDE) {
                effect_flags = 0x300;
            }
            /*
             * BUG: freeing a lifted familiar clears Koh's occupancy here. ACTOR_REMOVAL_BEGIN drops the carried flag, but
             * the cached sprite tile still names Koh's tile; the departure effect changes world position without
             * moving that tile. Preserve Koh's occupancy at removal. Found and documented by the Azure Dreams
             * community (adrando.com/guide/bugs.html).
             */
            update_map_cell_flags_with_item_limit(effect_x, effect_y, effect_flags);
        }
        unlink_entity_node(actor);
        update_flags = &object_flag_block.flags;
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        *update_flags |= OBJECT_REMOVE_PENDING;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
    return 0;
}
