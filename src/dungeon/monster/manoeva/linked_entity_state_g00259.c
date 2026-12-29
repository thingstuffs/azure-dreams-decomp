#include "dungeon/item/monster_resource_slots_g00325.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_ids.h"
/* Manoeva's transformation: starting it, following the stand-in and taking the record back when the stand-in is
 * removed. */
#include "dungeon/monster/manoeva/linked_entity_state_g00259.h"
#include "dungeon/monster/manoeva.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/item/monster_slot_types.h"
#include "dungeon/level.h"

/* While Manoeva's stand-in lives, keeps to its tile and fades it out if its monster data is unloaded; once it is
 * removed, takes its record back as Manoeva. */
void update_manoeva_stand_in_and_restore(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectNodeHeader *linked_object;
    ActorRecord *linked_state;
    ActorRecord *linked_actor;
    SpriteFrameState *source_object;
    PlayerRecord *player;
    ActorRecord *player_actor;
    struct MonsterResourceSlot *kind_entry;
    s16 slot_index;
    s16 sleep_status;
    u8 kind_unlisted;
    u8 can_release;
    s16 species;

    linked_object = body->action_data.nodes[0];
    linked_state = NODE_BODY(linked_object);
    source_object = linked_object->sprite;
    sprite->tile_x = source_object->tile_x;
    sprite->tile_y = source_object->tile_y;
    actor->creature.ground_height = linked_state->creature.ground_height;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

    linked_object = body->action_data.nodes[0];
    if (linked_object->flags & NODE_REMOVE) {
        if ((linked_state->creature.species == MONSTER_MANOEVA) && (linked_state->creature.hp != 0)) {
            actor->creature.pending_turn_updates = 1;
        }
        /* BUG: A missing slot returns -1. Both stores use it unchecked, writing before their arrays. */
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            slot_index = find_player_familiar_slot(linked_state);
            player_actor = dungeon_player_actor;
            player = (PlayerRecord *)player_actor;
            player->actor.tail.player.familiars[slot_index] = actor;
            player->replaced_familiars[slot_index] = 0;
            if (player_actor->creature.target == linked_state) {
                player_actor->creature.target = actor;
            }
        }

        /*
         * BUG: Oleem removes a living item-form Manoeva without reserving its reappearance. This test skips
         * the extra count, but both the fade-in and pentagram later decrement it, leaving -1 until the watchdog resets
         * it.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if ((linked_state->creature.species != MONSTER_MANOEVA) && (linked_state->creature.hp == 0)) {
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }

        actor->creature.property_flags = 0;
        actor->creature.state_flags = 0;
        copy_entity_record(actor, &linked_state->creature);
        actor->creature.property_flags &= ~ACTOR_STAND_IN;
        sleep_status = get_entity_effect_value(&actor->creature, STATUS_SLEEP);
        if (sleep_status != 0) {
            actor->creature.state_flags |= ACTOR_ASLEEP;
        } else {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
        }

        actor->creature.species = MONSTER_MANOEVA;
        insert_node_before_primary_actor(NODE_HEADER(body));
        actor->creature.target = linked_state->creature.target;
        begin_manoeva_reappearance(body, position, sprite, actor);
        body->action_data.nodes[0] = 0;
        return;
    }

    if ((((s8)linked_state->creature.species - 1) < 0) ||
        (linked_state->creature.species == MONSTER_MANOEVA) ||
        (body->action_phase != 0)) {
        return;
    }

    linked_actor = NODE_BODY(linked_object);
    species = linked_actor->creature.species;
    kind_entry = find_monster_entry_by_type_and_id(species, MONSTER_SLOT_FLOOR);
    if (kind_entry == 0) {
        kind_unlisted = 1;
    } else {
        kind_unlisted = kind_entry->resource_id != species;
    }
    can_release = kind_unlisted;
    if (can_release == 0) {
        return;
    }

    kind_entry = find_monster_entry_by_type_and_id(species, MONSTER_SLOT_FAMILIAR);
    if ((kind_entry != 0) && (kind_entry->resource_id == species)) {
        kind_unlisted = 0;
    }
    can_release = kind_unlisted;
    if (can_release == 0) {
        return;
    }

    if (g_dungeon_status.active_actor == linked_state) {
        g_dungeon_status.active_actor = 0;
    }
    begin_actor_fade_out(linked_state, NODE_HEADER(linked_state)->position,
                  NODE_HEADER(linked_state)->sprite, linked_state);
    body->action_phase++;
}

/* Starts Manoeva's transformation once no activity is pending. */
void begin_manoeva_transform(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *entity) {

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    if (has_pending_dungeon_activity(entity) == 0) {

        body->action_id = MANOEVA_STATE_TRANSFORM;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        SELECT_VIEW_FRAMES(animation, manoeva_transform_direction_frames, entity->creature.facing);

        body->action_timer = 0;
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
}

/* Starts Manoeva's reappearance, the fade-in after the link, with the sprite unpaused and status tint off. */
void begin_manoeva_reappearance(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = MANOEVA_STATE_REAPPEAR;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_timer = 0;
    actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
}
