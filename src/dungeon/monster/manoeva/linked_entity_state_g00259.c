#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_ids.h"
/* Transfers state between linked objects and initializes or resets Manoeva's action state. */
#include "dungeon/monster/manoeva/linked_entity_state_g00259.h"
#include "dungeon/monster/manoeva.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"
#include "dungeon/level.h"

/* Copies linked object data and transfers or releases its state. */
void transfer_linked_object_state(ActorRecord *owner, ObjectPosition *object_id, SpriteFrameState *dest_object, ActorRecord *dest_state) {
    ObjectNodeHeader *linked_object;
    ActorRecord *linked_state;
    SpriteFrameState *source_object;
    PlayerRecord *state_slot;
    ActorRecord *state_table;
    u8 *kind_entry;
    s32 call_result;
    u8 kind_unlisted;
    u8 can_release;
    s32 state_kind;
    u8 kind_byte;

    linked_object = owner->unk_A4.address;
    linked_state = NODE_BODY(linked_object);
    source_object = linked_object->sprite;
    dest_object->tile_x = source_object->tile_x;
    dest_object->tile_y = source_object->tile_y;
    dest_state->ground_height = linked_state->ground_height;
    set_record_integer_tile_center(object_id, dest_object->tile_x, dest_object->tile_y);

    linked_object = owner->unk_A4.address;
    if (linked_object->flags & NODE_REMOVE) {
        if ((linked_state->species == 0x1E) && (linked_state->hp != 0)) {
            dest_state->pending_turn_updates = 1;
        }
        /* BUG: A missing slot returns -1. Both stores use it unchecked, writing before their arrays. */
        if (dest_state->flags14 & ACTOR_PARTY_MEMBER) {
            call_result = find_linked_object_slot_index(linked_state);
            state_table = dungeon_actor_ring_anchor;
            state_slot = (PlayerRecord *)state_table;
            state_slot->actor.tail.player.familiars[(s16)call_result] = dest_state;
            state_slot->menu_alternate[(s16)call_result] = 0;
            if (state_table->target == linked_state) {
                state_table->target = dest_state;
            }
        }

        /*
         * BUG: Oleem removes a living item-form Manoeva without reserving its reappearance. This test skips
         * the extra count, but both the fade-in and pentagram later decrement it, leaving -1 until the watchdog resets
         * it.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if ((linked_state->species != 0x1E) && (linked_state->hp == 0)) {
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }

        dest_state->flags14 = 0;
        dest_state->flags1C = 0;
        copy_entity_record(dest_state, linked_state);
        dest_state->flags14 = (u32)(dest_state->flags14 & (0xDFFFFFFF));
        call_result = get_entity_effect_value(dest_state, STATUS_SLEEP);
        if ((call_result << 16) != 0) {
            dest_state->flags1C = (dest_state->flags1C | (ACTOR_ASLEEP));
        } else {
            dest_state->flags1C = (dest_state->flags1C & (~0x200));
        }

        dest_state->species = 0x1E;
        insert_node_before_primary_actor(NODE_HEADER(owner));
        dest_state->target = linked_state->target;
        reset_linked_entity_state(owner, object_id, dest_object, dest_state);
        owner->unk_A4.value = 0;
        return;
    }

    if ((((s8)linked_state->species - 1) < 0) ||
        (linked_state->species == 0x1E) ||
        (owner->action_phase != 0)) {
        return;
    }

    state_kind = ((ActorRecord *)NODE_BODY(linked_object))->species;
    kind_byte = state_kind;
    kind_entry = find_monster_entry_by_type_and_id(kind_byte, 1);
    if (kind_entry == 0) {
        kind_unlisted = 1;
    } else {
        kind_unlisted = kind_entry[1] != kind_byte;
    }
    can_release = kind_unlisted;
    if (can_release == 0) {
        return;
    }

    kind_entry = find_monster_entry_by_type_and_id(state_kind, 3);
    if ((kind_entry != 0) && (kind_entry[1] == state_kind)) {
        kind_unlisted = 0;
    }
    can_release = kind_unlisted;
    if (can_release == 0) {
        return;
    }

    if (g_dungeon_status.active_actor == linked_state) {
        g_dungeon_status.active_actor = 0;
    }
    begin_actor_flagged_action(linked_state, NODE_HEADER(linked_state)->position,
                  NODE_HEADER(linked_state)->sprite, linked_state);
    owner->action_phase++;
}

/*
 * Starts Manoeva's directional action when dungeon activity permits, marks its state, and
 * increments the activity count.
 */
void begin_manoeva_action_23(ActorRecord *action, ObjectPosition *unused, SpriteFrameState *animation, ActorRecord *entity) {

    if (g_dungeon_status.flags & 0x2000) {
        entity->movement_queue_state &= 0x7F;
        return;
    }

    if ((has_pending_dungeon_activity(entity) << 16) == 0) {
        s32 direction;

        action->action_id = 0x17;
        action->action_phase = 0;
        action->unk_8C.handler = 0;
        animation->frameTable = manoeva_action_23_direction_frames;

        direction = VIEW_DIRECTION(entity->facing);
        select_sprite_entry(animation, manoeva_action_23_direction_frames[direction], 0);

        action->action_timer = 0;
        entity->flags1C |= 0x10000000;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}

/* Resets state to code 0x19 and updates the associated record flags. */
void reset_linked_entity_state(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *flag_record, ActorRecord *record) {
    state->action_id = 0x19;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
    flag_record->flags = (u16) (flag_record->flags & ~SPRITE_ANIM_PAUSED);
    state->action_timer = 0;
    record->flags1C = (record->flags1C | 0x10000000);
}
