#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/nyuel_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Takes Nyuel through sleep: darkens its sprite, takes its sleeping turns, in which it may wake if the player is
 * near, then brightens it and hands back to its behavior. */
void update_sleeping_nyuel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 entity_flags;
    u8 shade;
    u8 *facing_frames;
    s32 cleared_flags_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        shade = sprite->color.c.b - 0xC;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = nyuel_sleep_direction_frames;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
                            facing_frames[VIEW_DIRECTION(actor->creature.facing)],
                            0);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            if (sprite->flags & SPRITE_OFFSCREEN) {
                s32 cleared_flags;

                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                cleared_flags = actor->creature.state_flags & ~ACTOR_NO_STATUS_TINT;
                actor->creature.state_flags = cleared_flags & ~ACTOR_ASLEEP;
                body->action_callback.handler = update_nyuel_turn;
                return;
            }
        } else {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, position, sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            entity_flags = actor->creature.state_flags;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_monster(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *primary_actor = primary_actor_record;

                previous_node = primary_actor->creature.previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (move_actor_after_in_turn_order(actor,
                                                   previous_actor) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *player_sprite = &reference_tile_object;
                s8 room_index = sprite->room_index;

                if (((room_index == player_sprite->room_index) && (room_index >= 0)) ||
                    (get_tile_chebyshev_distance(player_sprite, sprite) < WAKE_RANGE_TILES)) {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }

            if (sprite->flags & SPRITE_OFFSCREEN) {
                s32 cleared_flags;

                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                cleared_flags = actor->creature.state_flags & ~ACTOR_NO_STATUS_TINT;
                actor->creature.state_flags = cleared_flags & ~ACTOR_ASLEEP;
                body->action_callback.handler = update_nyuel_turn;
                return;
            }
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_timer = 6;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        shade = sprite->color.c.b + 0xC;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        cleared_flags_2 = actor->creature.state_flags & ~ACTOR_NO_STATUS_TINT;
        actor->creature.state_flags = cleared_flags_2 & ~ACTOR_ASLEEP;
        body->action_callback.handler = update_nyuel_turn;

        return;
    }
}
