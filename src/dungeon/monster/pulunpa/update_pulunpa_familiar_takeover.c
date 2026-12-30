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
#include "shared/audio_commands.h"

/* Runs Pulunpa's takeover: recalls the target familiar off the floor, then spends 8 MP, joins the player's side and
 * follows. */
void update_pulunpa_familiar_takeover(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 state = body->action_phase;
    ActorRecord *target = actor->creature.target;
    s16 sound_frame;
    ActorRecord *saved_target;
    ActorRecord *player_actor;
    u16 saved_action_param;
    u8 actor_index;
    ObjectPosition *reference_position;
    SpriteFrameState *reference_tile;
    SpriteFrameState *sprite_alias;

    switch (state) {
    case 0:
        {
            sound_frame = 3;
            if ((sprite->frame_index == sound_frame) &&
                (sprite->flags & SPRITE_ANIM_STEPPED)) {
                play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
            }
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                body->action_phase++;
                return;
            }
            return;
        }

    case 1:
        saved_action_param = dungeon_player_actor->actor.creature.action_param;
        saved_target = dungeon_player_actor->actor.creature.target;
        actor_index = find_player_familiar_slot(target);
        reference_position = &view_reference_entity;
        reference_tile = &reference_tile_object;
        player_actor = &dungeon_player_actor->actor;
        body->tail.scratch.pulunpa.slot = actor_index;
        player_actor->creature.action_param = actor_index;
        dungeon_player_actor->actor.creature.target = target;
        store_recalled_familiar(dungeon_player_actor, reference_position, reference_tile, &dungeon_player_actor->actor);
        dungeon_player_actor->actor.creature.target = saved_target;
        dungeon_player_actor->actor.creature.action_param = saved_action_param;
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        body->action_phase++;
        return;

    case 2:
        {
            u8 *slot_states;
            SpriteFrameState *tile;
            u8 x;
            u8 y;
            s32 tile_mask;

            if (!(target->creature.state_flags & ACTOR_SHRINK_DONE)) {
                return;
            }

            dungeon_player_actor->actor.tail.player.familiars[body->tail.scratch.pulunpa.slot] = 0;
            dungeon_player_actor->familiar_items[body->tail.scratch.pulunpa.slot] = 0;
            decrement_monster_entry_count(target->creature.species, MONSTER_SLOT_FAMILIAR);
            tile = NODE_HEADER(target)->sprite;
            x = tile->tile_x;
            y = tile->tile_y;
            tile_mask = (target->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK;
            update_map_cell_flags_with_item_limit(x, y, tile_mask);
            unlink_entity_node(target);
            NODE_MARK_REMOVE(target);

            slot_states = dungeon_player_actor->familiar_slot_state;
            slot_states[body->tail.scratch.pulunpa.slot] = COLLAR_HELD_BY_PULUNPA;
            body->tail.scratch.pulunpa.recalled_slot_plus_one = body->tail.scratch.pulunpa.slot + 1;
            body->action_phase++;
            return;
        }

    case 3:
        sprite_alias = sprite;

        spend_actor_mp(actor, MP_POINTS(8));
        actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        update_map_cell_flags_with_item_limit(sprite_alias->tile_x, sprite_alias->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
        set_tile_flags_or_count_occupant(sprite_alias->tile_x, sprite_alias->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        actor->creature.ai_mode = FAMILIAR_FOLLOWS;
        show_pulunpa_collar_takeover_message(actor->creature.target);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_pulunpa_behavior;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;

        return;
    }
}
