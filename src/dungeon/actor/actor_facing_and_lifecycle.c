#include "dungeon/actor/state_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
/* Refresh directional frames and start pending arrivals, recalls or removals when activity permits. */
#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/monster_ids.h"
static s32 has_direct_actor_sprite_frames(ActorRecord *actor);
#include "dungeon/player/object/action_state.h"
#include "engine/texture.h"
#include "slus.h"
#include "shared/sprite_source.h"

#include "dungeon/actor/lifecycle.h"
#include "shared/actor_action_flags.h"

static s32 has_direct_actor_sprite_frames(ActorRecord *actor) {
    if (NODE_HEADER(actor)->sprite->frame_entry == NULL) {
        return 1;
    }

    return actor->creature.species >= MONSTER_FROG && actor->creature.species <= MONSTER_SALAMAN;
}

/* Updates directional sprite frames and starts pending actor actions when dungeon activity allows. */
s32 refresh_actor_facing_and_lifecycle(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    void *active_entity;
    s32 property_flags;
    s32 direction;
    s32 action_type;
    u16 action_flags;

    if (actor->creature.property_flags & ACTOR_MOTION_HELD) {
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (body->sprite_direction != direction) {
            if (has_direct_actor_sprite_frames(actor) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                                              sprite->frame_index);
                body->sprite_direction = direction;
            } else {
                u8 *frames = sprite->frameTable;
                set_sprite_group_frame(sprite, frames[direction],
                                       sprite->frame_index);
                body->sprite_direction = direction;
            }
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        advance_sprite_animation_and_textures(sprite);
        return 1;
    }

    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        action_flags = actor->creature.action_flags;
        if (action_flags & ACTOR_ACTION_PENDING) {
            if (!(action_flags & ACTOR_ACTION_AUTOMATIC)) {
                action_type = action_flags & ACTOR_ACTION_CODE_MASK;
                if ((action_type >= TURN_ACTION_COMBINED_1 && action_type <= TURN_ACTION_COMBINED_3) ||
                    (action_type == TURN_ACTION_WAIT)) {
                    actor->creature.action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
                }
            }
        }
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        if (body->action_state_flags & ACTION_WAS_OFFSCREEN) {
            direction = VIEW_DIRECTION(actor->creature.facing);
            if (has_direct_actor_sprite_frames(actor) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                                              sprite->frame_index);
            } else {
                u8 *frames = sprite->frameTable;
                set_sprite_group_frame(sprite, frames[direction],
                                       sprite->frame_index);
            }
            body->action_state_flags &= ~ACTION_WAS_OFFSCREEN;
        }
    } else {
        body->action_state_flags |= ACTION_WAS_OFFSCREEN;
    }

    if ((actor->creature.state_flags & ACTOR_PLAYER_SIDE) ||
        (actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        if (body->action_id < ACTOR_STATE_FADE_IN || body->action_id > ACTOR_STATE_FADE_OUT) {
            if (actor->creature.pending_turn_updates == 0) {
                if (pending_marked_actor_count == 0) {
                    if (has_pending_dungeon_activity(actor) != 0) {
                        return 0;
                    }
                } else {
                    active_entity = g_dungeon_status.active_actor;
                    if (active_entity != actor) {
                        if ((g_dungeon_status.pending_display_owner == NULL) && (active_entity == NULL) &&
                            (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
                            !(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) &&
                            (actor->creature.town_monster_slot == TOWN_MONSTER_SPLIT_BODY)) {
                            g_dungeon_status.active_actor = actor;
                        } else {
                            return 0;
                        }
                    }
                    if (actor->creature.town_monster_slot != TOWN_MONSTER_SPLIT_BODY) {
                        return 0;
                    }
                }
                if (actor->creature.state_flags & ACTOR_LEAVE_PENDING) {
                    u32 party_bit_or_action;

                    body->action_callback.handler = NULL;
                    property_flags = actor->creature.property_flags;
                    actor->creature.state_flags &= ~ACTOR_LEAVE_PENDING;
                    if (property_flags & ACTOR_STAND_IN) {
                        actor->creature.property_flags = property_flags | ACTOR_LEAVE_AFTER_FADE;
                        begin_actor_fade_out(body, position, sprite, actor);
                        return 0;
                    }
                    actor->creature.property_flags = property_flags & ~ACTOR_LEAVE_AFTER_FADE;
                    party_bit_or_action = property_flags & ACTOR_PARTY_MEMBER;
                    if (party_bit_or_action) {
                        party_bit_or_action = ACTOR_STATE_RECALL;
                    } else {
                        party_bit_or_action = ACTOR_STATE_REMOVAL;
                    }
                    body->action_id = party_bit_or_action;
                    body->action_phase = 0;
                } else if (actor->creature.state_flags & ACTOR_ARRIVE_PENDING) {
                    body->action_callback.handler = NULL;
                    actor->creature.movement_queue_state = 0;
                    actor->creature.state_flags &= ~ACTOR_ARRIVE_PENDING;
                    if (actor->creature.property_flags & ACTOR_STAND_IN) {
                        begin_actor_fade_draw(body, position, sprite, actor);
                        return 0;
                    }
                    body->action_id = ACTOR_STATE_ARRIVE;
                    body->action_phase = 0;
                }
            }
        }
    }
    return 0;
}
