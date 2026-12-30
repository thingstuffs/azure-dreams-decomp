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
void begin_pending_leave_or_arrival(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    void *active_entity;
    s32 entity_flags;
    s32 party_bit_or_state;

    if ((entity->creature.state_flags & ACTOR_PLAYER_SIDE) || (entity->creature.property_flags & ACTOR_PARTY_MEMBER)) {
        if (actor->action_id < 0x13 || actor->action_id > 0x14) {
            if (entity->creature.pending_turn_updates == 0) {
                if (pending_marked_actor_count == 0) {
                    if (has_pending_dungeon_activity(entity) != 0) {
                        return;
                    }
                } else {
                    active_entity = g_dungeon_status.active_actor;
                    if (active_entity != entity) {
                        if (!((g_dungeon_status.pending_display_owner == 0) && (active_entity == 0) &&
                              (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
                              !(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) &&
                              (entity->creature.town_monster_slot == TOWN_MONSTER_SPLIT_BODY))) {
                            return;
                        }
                        g_dungeon_status.active_actor = entity;
                    }
                    if (entity->creature.town_monster_slot != TOWN_MONSTER_SPLIT_BODY) {
                        return;
                    }
                }
                if (entity->creature.state_flags & ACTOR_LEAVE_PENDING) {
                    actor->action_callback.handler = 0;
                    entity_flags = entity->creature.property_flags;
                    entity->creature.state_flags &= ~ACTOR_LEAVE_PENDING;
                    if (entity_flags & ACTOR_STAND_IN) {
                        entity->creature.property_flags = entity_flags | ACTOR_LEAVE_AFTER_FADE;
                        actor->tail.scratch.manoeva.disguised = 0;
                        begin_actor_fade_out(actor, position, sprite, entity);
                        return;
                    }
                    entity->creature.property_flags = entity_flags & ~ACTOR_LEAVE_AFTER_FADE;
                    party_bit_or_state = entity_flags & ACTOR_PARTY_MEMBER;
                    if (!party_bit_or_state) {
                        party_bit_or_state = ACTOR_STATE_REMOVAL;
                    } else {
                        party_bit_or_state = ACTOR_STATE_RECALL;
                    }
                    actor->action_id = party_bit_or_state;
                    actor->action_phase = 0;
                } else if (entity->creature.state_flags & ACTOR_ARRIVE_PENDING) {
                    actor->action_callback.handler = 0;
                    entity->creature.movement_queue_state = 0;
                    entity->creature.state_flags &= ~ACTOR_ARRIVE_PENDING;
                    if (entity->creature.property_flags & ACTOR_STAND_IN) {
                        begin_actor_fade_draw(actor, position, sprite, entity);
                        return;
                    }
                    actor->action_id = ACTOR_STATE_ARRIVE;
                    actor->action_phase = 0;
                }
            }
        }
    }
}

/* Runs actor callbacks, advances motion, and updates ground contact and rendering. */
void update_actor_motion_and_rendering(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 global_flags = g_dungeon_status.flags;
    ActorRecord *actor_alias = actor;
    s16 previous_turn_updates;
    ActorActionHandler callback;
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

    begin_pending_leave_or_arrival(actor, motion, sprite, actor);

    callback = actor->action_callback.handler;
    if (callback != 0) {
        callback(actor, motion, sprite, actor);
    }

    actor_render_callbacks[actor->action_id](actor, motion, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, motion, sprite, actor);
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    }
    sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (actor->action_state_flags & ACTION_NO_GRAVITY) {
        actor->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (actor->fall_ticks * 5) << 14;
        actor->fall_ticks++;
    }

    actor->height_offset.value += motion->velocity_z.v;

    if (!(actor->action_state_flags & ACTION_NO_LANDING) &&
        (ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
             actor_alias->creature.ground_height - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
        old_height = actor_alias->creature.ground_height;
        if ((actor->height_offset.parts.high + actor_alias->creature.ground_height) < ground_height) {
            actor_alias->creature.state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (ground_height >= actor_alias->creature.ground_height) {
                actor->height_offset.value = 0;
            } else {
                actor->height_offset.parts.high = ground_height - old_height;
            }
            actor->fall_ticks = 0;
            motion->velocity_z.v = 0;
            actor_alias->creature.state_flags |= ACTOR_GROUNDED;
        }
        if (actor_alias->creature.state_flags & ACTOR_REFRESH_GROUND) {
            actor_alias->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                actor_alias->creature.ground_height - HEIGHT_STEP);
            actor->height_offset.parts.high += actor_alias->creature.ground_height - ground_height;
            actor_alias->creature.ground_height = ground_height;
        }
    } else {
        actor_alias->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = actor_alias->creature.ground_height + actor->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
