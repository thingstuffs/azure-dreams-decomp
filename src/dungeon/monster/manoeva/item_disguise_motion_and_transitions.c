#include "dungeon/actor/state_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
/* Updates pending actor actions, motion, and rendering. */
#include "dungeon/monster/manoeva/item_disguise_motion_and_transitions.h"
#include "dungeon/effect.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/item.h"

/* Starts the pending departure or arrival of a party or player side actor, once it has no turn left and the dungeon
 * allows it. */
void begin_pending_leave_or_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    void *active_entity;
    s32 entity_flags;
    s32 party_bit_or_state;

    if ((actor->creature.state_flags & ACTOR_PLAYER_SIDE) || (actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        if (body->action_id < ACTOR_STATE_FADE_IN || body->action_id > ACTOR_STATE_FADE_OUT) {
            if (actor->creature.pending_turn_updates == 0) {
                if (pending_marked_actor_count == 0) {
                    if (has_pending_dungeon_activity(actor) != 0) {
                        return;
                    }
                } else {
                    active_entity = g_dungeon_status.active_actor;
                    if (active_entity != actor) {
                        if (!((g_dungeon_status.pending_display_owner == NULL) && (active_entity == NULL) &&
                              (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
                              !(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) &&
                              (actor->creature.town_monster_slot == TOWN_MONSTER_SPLIT_BODY))) {
                            return;
                        }
                        g_dungeon_status.active_actor = actor;
                    }
                    if (actor->creature.town_monster_slot != TOWN_MONSTER_SPLIT_BODY) {
                        return;
                    }
                }
                if (actor->creature.state_flags & ACTOR_LEAVE_PENDING) {
                    body->action_callback.handler = NULL;
                    entity_flags = actor->creature.property_flags;
                    actor->creature.state_flags &= ~ACTOR_LEAVE_PENDING;
                    if (entity_flags & ACTOR_STAND_IN) {
                        actor->creature.property_flags = entity_flags | ACTOR_LEAVE_AFTER_FADE;
                        body->tail.scratch.manoeva.disguised = 0;
                        begin_actor_fade_out(body, position, sprite, actor);
                        return;
                    }
                    actor->creature.property_flags = entity_flags & ~ACTOR_LEAVE_AFTER_FADE;
                    party_bit_or_state = entity_flags & ACTOR_PARTY_MEMBER;
                    if (!party_bit_or_state) {
                        party_bit_or_state = ACTOR_STATE_REMOVAL;
                    } else {
                        party_bit_or_state = ACTOR_STATE_RECALL;
                    }
                    body->action_id = party_bit_or_state;
                    body->action_phase = 0;
                } else if (actor->creature.state_flags & ACTOR_ARRIVE_PENDING) {
                    body->action_callback.handler = NULL;
                    actor->creature.movement_queue_state = 0;
                    actor->creature.state_flags &= ~ACTOR_ARRIVE_PENDING;
                    if (actor->creature.property_flags & ACTOR_STAND_IN) {
                        begin_actor_fade_draw(body, position, sprite, actor);
                        return;
                    }
                    body->action_id = ACTOR_STATE_ARRIVE;
                    body->action_phase = 0;
                }
            }
        }
    }
}

/* Runs actor callbacks, advances motion, and updates ground contact and rendering. */
void update_manoeva_item_disguise_motion(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 global_flags = g_dungeon_status.flags;
    ActorRecord *actor_alias = actor;
    s16 previous_turn_updates;
    ActorActionHandler callback;
    ActorActionHandler manoeva_item_disguise_action;
    s16 ground_height;
    u16 old_height;

    if (global_flags & TURN_ACTORS_CHOOSE) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = actor->creature.pending_turn_updates;
    actor->action_state_flags &= ~ACTION_WAS_OFFSCREEN;

    if (actor->creature.property_flags & ACTOR_MOTION_HELD) {
        return;
    }

    begin_pending_leave_or_arrival(actor, position, sprite, actor);

    callback = actor->action_callback.handler;
    if (callback != NULL) {
        callback(actor, position, sprite, actor);
    }

    manoeva_item_disguise_action = actor_render_callbacks[actor->action_id];
    manoeva_item_disguise_action(actor, position, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor);
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    }
    sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (actor->action_state_flags & ACTION_NO_GRAVITY) {
        actor->fall_ticks = 0;
    } else {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    }

    actor->height_offset.v += position->velocity_z.v;

    if (!(actor->action_state_flags & ACTION_NO_LANDING) &&
        (ground_height = sample_terrain_surface_height(
             position->x.w.i, position->y.w.i, actor_alias->creature.ground_height - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
        old_height = actor_alias->creature.ground_height;
        if ((actor->height_offset.w.i + actor_alias->creature.ground_height) < ground_height) {
            actor_alias->creature.state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (ground_height >= actor_alias->creature.ground_height) {
                actor->height_offset.v = 0;
            } else {
                actor->height_offset.w.i = ground_height - old_height;
            }
            actor->fall_ticks = 0;
            position->velocity_z.v = 0;
            actor_alias->creature.state_flags |= ACTOR_GROUNDED;
        }
        if (actor_alias->creature.state_flags & ACTOR_REFRESH_GROUND) {
            actor_alias->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                          actor_alias->creature.ground_height - HEIGHT_STEP);
            actor->height_offset.w.i += actor_alias->creature.ground_height - ground_height;
            actor_alias->creature.ground_height = ground_height;
        }
    } else {
        actor_alias->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = actor_alias->creature.ground_height + actor->height_offset.w.i;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
