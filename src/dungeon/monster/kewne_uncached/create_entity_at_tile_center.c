#include "shared/monster_ids.h"
#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
/* Kewne actor creation, script triggers, movement, and animation. */
#include "dungeon/monster/kewne_uncached/create_entity_at_tile_center.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "shared/item_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "engine/object.h"
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/actor/state.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Creates the actor at a tile center and installs its script, movement, and animation callbacks. */
ActorRecord *create_kewne_actor_at_tile(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectNodeHeader *node;
    SpriteFrameState *tile_state;
    ObjectPosition *position;
    ActorRecord *entity;

    entity = NULL;
    node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        if (active_action_object == 0) {
            active_action_object = node;
        }
        entity = NODE_BODY(node);
        node->update_callback = update_actor_scripts_and_motion;
        entity->creature.species = MONSTER_KEWNE_FIRST_VISIT;
        register_node(node, project_sprite_chain);
        tile_state = node->sprite;
        position = node->position;
        tile_state->tile_x = tile_x;
        tile_state->tile_y = tile_y;
        tile_state->frameTable = kewne_uncached_idle_direction_frames;
        position->x.w.i = tile_center(tile_state->tile_x);
        position->y.w.i = tile_center(tile_state->tile_y);
        position->z.w.i = spawn_height;
        entity->creature.facing = (get_direction_to_player(position) << DIRECTION_SHIFT);
        entity->creature.species = MONSTER_KEWNE;
        entity->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        entity->creature.state_flags |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        initialize_actor_sprite_and_animation(node, position, tile_state, spawn_flags);
        entity->action_id = ACTOR_STATE_NONE;
        entity->route_room = ROUTE_ROOM_NONE;
        entity->action_callback.handler = dispatch_kewne_uncached_actions;
        entity->height_offset.parts.high = HOVER_HEIGHT;
        entity->creature.species = MONSTER_KEWNE_FIRST_VISIT;
        entity->creature.state_flags |= ACTOR_HOVERING;
        try_move_actor_to_valid_position(entity, position, tile_state, entity);
    }
    return entity;
}

/* Kewne's first-floor tutorial. The talk state controls access to new lessons and the menu.
 * Each topic has a bit in event_flags so later updates can skip lessons already queued. */
enum {
    PULUNPA_SLEEP_UPDATES = 10,
    ATTACK_LESSON_LIMIT = 4,  /* at most three tiles away on each axis */

    KEWNE_BOB_ANGLE_STEP = 0xAA,
    SMALL_BOB_FIRST_FRAME = 1,
    SMALL_BOB_LAST_FRAME = 4,
    SMALL_BOB_SHIFT = 5,
    LARGE_BOB_SHIFT = 6
};

static __inline__ s32 kewne_talk_state(const ActorRecord *body) {
    return body->tail.scratch.kewne_uncached.event_state;
}

static __inline__ s32 lesson_was_queued(const ActorRecord *body, enum KewneExplanation topic) {
    return body->tail.scratch.kewne_uncached.event_flags & topic;
}

/* The player's sprite gives the tile. Check the whole units of the world position for the centre. */
static __inline__ s32 player_centered_x(void) {
    return tile_center(reference_tile_object.tile_x) == view_reference_entity.x.w.i;
}

static __inline__ s32 player_centered_y(void) {
    return tile_center(reference_tile_object.tile_y) == view_reference_entity.y.w.i;
}

/* Record the topic when queueing its script. The introduction uses a separate flag. */
static __inline__ void queue_lesson(ActorRecord *body, ActorRecord *actor,
                                    enum KewneExplanation topic) {
    u8 *script;

    switch (topic) {
    case KEWNE_TOLD_LIFT:       script = kewne_explains_lift_script;          break;
    case KEWNE_TOLD_WAIT:       script = kewne_explains_wait_script;          break;
    case KEWNE_TOLD_ABILITIES:  script = kewne_explains_abilities_script;     break;
    case KEWNE_TOLD_COMMANDS:   script = kewne_explains_commands_script;      break;
    case KEWNE_TOLD_RUN:        script = kewne_explains_run_script;           break;
    case KEWNE_TOLD_TURN:       script = kewne_explains_turn_script;          break;
    case KEWNE_TOLD_EQUIP:      script = kewne_explains_equip_script;         break;
    case KEWNE_TOLD_EGG:        script = kewne_explains_egg_script;           break;
    case KEWNE_TOLD_BALL:       script = kewne_explains_ball_script;          break;
    case KEWNE_TOLD_TRAPS:      script = kewne_explains_traps_script;         break;
    case KEWNE_TOLD_HEIGHT:     script = kewne_explains_height_script;        break;
    case KEWNE_TOLD_CAMERA:     script = kewne_explains_camera_script;        break;
    case KEWNE_TOLD_MAP:        script = kewne_explains_map_script;           break;
    case KEWNE_TOLD_FOOD:       script = kewne_explains_food_script;          break;
    case KEWNE_TOLD_ATTACK:     script = kewne_uncached_near_pulunpa_script;  break;
    default: return;
    }

    queue_pool_service_script(script);
    actor->creature.pending_turn_updates = 0;
    body->action_phase = 0;
    body->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
    body->tail.scratch.kewne_uncached.event_flags |= topic;
}

static __inline__ void queue_lesson_if_centered(ActorRecord *body, ActorRecord *actor,
                                                enum KewneExplanation topic) {
    if (player_centered_x() && player_centered_y()) {
        queue_lesson(body, actor, topic);
    }
}

static __inline__ void update_kewne_conversation(ActorRecord *body, ObjectPosition *motion,
                                                 SpriteFrameState *sprite, ActorRecord *actor,
                                                 const u16 *opposite_direction) {
    /* Keep both player action IDs so the lift lesson can recognise the preceding action. */
    if (kewne_previous_player_action_id != kewne_player_action_id) {
        kewne_previous_player_action_id = kewne_player_action_id;
    }
    if (kewne_player_action_id != dungeon_player_actor->actor.action_id) {
        kewne_player_action_id = dungeon_player_actor->actor.action_id;
    }

    /* Keep facing the player during the introduction. Only an idle player turns back. */
    if (kewne_talk_state(body) == KEWNE_TALK_FACES_PLAYER) {
        s32 direction = get_direction_to_player(motion);

        body->creature.facing = direction << DIRECTION_SHIFT;
        if (kewne_talk_state(body) == KEWNE_TALK_FACES_PLAYER &&
            dungeon_player_actor->actor.action_id == ACTOR_STATE_NO_OP) {
            dungeon_player_actor->actor.creature.facing =
                opposite_direction[direction & DIRECTION_MASK] << DIRECTION_SHIFT;
        }
    }

    /* When the script ends, Kewne can try to move to a valid tile again. */
    if (kewne_talk_state(body) == KEWNE_TALK_ENDS) {
        body->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_NONE;
        try_move_actor_to_valid_position(body, motion, sprite, actor);
    }

    /* During dialogue, use up pending turns. Status timers and MP stand still while the scene is scripted. */
    if (kewne_talk_state(body) != KEWNE_TALK_NONE) {
        update_actor_status_and_mp(actor);
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
    }
}

static __inline__ void update_pulunpa_sleep(ActorRecord *body) {
    /* Crossing either passage tile sets the wake flag even between tile centres. */
    if ((reference_tile_object.tile_x == 54 && reference_tile_object.tile_y == 37) ||
        (reference_tile_object.tile_x == 55 && reference_tile_object.tile_y == 37)) {
        body->tail.scratch.kewne_uncached.event_flags |= KEWNE_PULUNPA_AWAKE;
    }

    if (!(body->tail.scratch.kewne_uncached.event_flags & KEWNE_PULUNPA_AWAKE)) {
        if (kewne_event_pulunpa_node != NULL) {
            set_or_clear_actor_status_slot(NODE_BODY(kewne_event_pulunpa_node),
                                           STATUS_SLEEP, PULUNPA_SLEEP_UPDATES);
        }
    } else if (kewne_event_pulunpa_node != NULL) {
        end_actor_status_effects(NODE_BODY(kewne_event_pulunpa_node), STATUS_SLEEP);
        kewne_event_pulunpa_node = NULL;
    }
}

/* The caller checks the topic once. The tile check leaves any action trigger independent. */
static __inline__ void queue_lesson_if_on_tile(ActorRecord *body, ActorRecord *actor,
                                               enum KewneExplanation topic) {
    const SpriteFrameState *tile = &reference_tile_object;

    switch (topic) {
    case KEWNE_TOLD_LIFT:
        if ((tile->tile_x == 25 && tile->tile_y == 5) ||
            (tile->tile_x == 25 && tile->tile_y == 6)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_WAIT:
        if ((tile->tile_x == 45 && tile->tile_y == 43) ||
            (tile->tile_x == 45 && tile->tile_y == 44)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_ABILITIES:
        if ((tile->tile_x == 54 && tile->tile_y == 11) ||
            (tile->tile_x == 55 && tile->tile_y == 11)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_COMMANDS:
        if ((tile->tile_x == 54 && tile->tile_y == 18) ||
            (tile->tile_x == 55 && tile->tile_y == 18)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_RUN:
        if ((tile->tile_x == 7 && tile->tile_y == 29) ||
            (tile->tile_x == 8 && tile->tile_y == 29)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_TURN:
        if ((tile->tile_x == 30 && tile->tile_y == 41) ||
            (tile->tile_x == 31 && tile->tile_y == 41) ||
            (tile->tile_x == 32 && tile->tile_y == 41)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_TRAPS:  /* row 22, columns 28 through 34 */
        if ((tile->tile_x == 28 && tile->tile_y == 22) ||
            (tile->tile_x == 29 && tile->tile_y == 22) ||
            (tile->tile_x == 30 && tile->tile_y == 22) ||
            (tile->tile_x == 31 && tile->tile_y == 22) ||
            (tile->tile_x == 32 && tile->tile_y == 22) ||
            (tile->tile_x == 33 && tile->tile_y == 22) ||
            (tile->tile_x == 34 && tile->tile_y == 22)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_HEIGHT:
        if ((tile->tile_x == 54 && tile->tile_y == 32) ||
            (tile->tile_x == 55 && tile->tile_y == 32)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_CAMERA:  /* column 30, rows 3 through 8 */
        if ((tile->tile_x == 30 && tile->tile_y == 3) ||
            (tile->tile_x == 30 && tile->tile_y == 4) ||
            (tile->tile_x == 30 && tile->tile_y == 5) ||
            (tile->tile_x == 30 && tile->tile_y == 6) ||
            (tile->tile_x == 30 && tile->tile_y == 7) ||
            (tile->tile_x == 30 && tile->tile_y == 8)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_MAP:  /* three columns on each of two rows */
        if ((tile->tile_x == 30 && tile->tile_y == 44) ||
            (tile->tile_x == 31 && tile->tile_y == 44) ||
            (tile->tile_x == 32 && tile->tile_y == 44) ||
            (tile->tile_x == 30 && tile->tile_y == 45) ||
            (tile->tile_x == 31 && tile->tile_y == 45) ||
            (tile->tile_x == 32 && tile->tile_y == 45)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    case KEWNE_TOLD_FOOD:  /* row 18, the same columns as the traps */
        if ((tile->tile_x == 28 && tile->tile_y == 18) ||
            (tile->tile_x == 29 && tile->tile_y == 18) ||
            (tile->tile_x == 30 && tile->tile_y == 18) ||
            (tile->tile_x == 31 && tile->tile_y == 18) ||
            (tile->tile_x == 32 && tile->tile_y == 18) ||
            (tile->tile_x == 33 && tile->tile_y == 18) ||
            (tile->tile_x == 34 && tile->tile_y == 18)) {
            queue_lesson_if_centered(body, actor, topic);
        }
        break;
    default:
        return;
    }
}

static __inline__ void check_tile_only_lesson(ActorRecord *body, ActorRecord *actor,
                                              enum KewneExplanation topic) {
    if (kewne_talk_state(body) == KEWNE_TALK_NONE && !lesson_was_queued(body, topic)) {
        queue_lesson_if_on_tile(body, actor, topic);
    }
}

static __inline__ void check_control_lessons(ActorRecord *body, ActorRecord *actor,
                                             const GameWork *game_work) {
    /* Lift, wait, run and turn can each queue twice if the tile and action both match. */
    if (kewne_talk_state(body) == KEWNE_TALK_NONE &&
        !lesson_was_queued(body, KEWNE_TOLD_LIFT)) {
        queue_lesson_if_on_tile(body, actor, KEWNE_TOLD_LIFT);
        if (dungeon_player_actor->actor.action_id != PLAYER_STATE_MENU &&
            dungeon_player_actor->actor.action_id != PLAYER_STATE_LIFT &&
            (kewne_previous_player_action_id == PLAYER_STATE_LIFT ||
             kewne_previous_player_action_id == PLAYER_STATE_PUT_DOWN ||
             kewne_previous_player_action_id == PLAYER_STATE_THROW ||
             kewne_player_action_id == PLAYER_STATE_LIFT ||
             kewne_player_action_id == PLAYER_STATE_PUT_DOWN ||
             kewne_player_action_id == PLAYER_STATE_THROW)) {
            queue_lesson(body, actor, KEWNE_TOLD_LIFT);
        }
    }

    if (kewne_talk_state(body) == KEWNE_TALK_NONE &&
        !lesson_was_queued(body, KEWNE_TOLD_WAIT)) {
        queue_lesson_if_on_tile(body, actor, KEWNE_TOLD_WAIT);
        if (dungeon_player_actor->actor.action_id == PLAYER_STATE_WAIT_TURN) {
            queue_lesson(body, actor, KEWNE_TOLD_WAIT);
        }
    }

    /* The two familiar lessons have only location triggers. */
    check_tile_only_lesson(body, actor, KEWNE_TOLD_ABILITIES);
    check_tile_only_lesson(body, actor, KEWNE_TOLD_COMMANDS);

    if (kewne_talk_state(body) == KEWNE_TALK_NONE &&
        !lesson_was_queued(body, KEWNE_TOLD_RUN)) {
        queue_lesson_if_on_tile(body, actor, KEWNE_TOLD_RUN);
        if (dungeon_player_actor->actor.action_id != PLAYER_STATE_MENU &&
            (game_work->controller.pressed & PAD_CIRCLE)) {
            queue_lesson(body, actor, KEWNE_TOLD_RUN);
        }
    }

    if (kewne_talk_state(body) == KEWNE_TALK_NONE &&
        !lesson_was_queued(body, KEWNE_TOLD_TURN)) {
        queue_lesson_if_on_tile(body, actor, KEWNE_TOLD_TURN);
        if (dungeon_player_actor->actor.action_id != PLAYER_STATE_MENU &&
            (game_work->controller.held & PAD_TRIANGLE)) {
            queue_lesson(body, actor, KEWNE_TOLD_TURN);
        }
    }
}

/* Search from the first slot for each topic. A second copy of the item adds no script. */
static __inline__ void check_inventory_lesson(ActorRecord *body, ActorRecord *actor,
                                              u8 kind, u8 subtype, enum KewneExplanation topic) {
    s32 scan_index;

    if (kewne_talk_state(body) != KEWNE_TALK_NONE ||
        lesson_was_queued(body, topic) ||
        dungeon_player_actor->actor.action_id == PLAYER_STATE_PICKUP) {
        return;
    }

    for (scan_index = 0; scan_index < CARRIED_ITEM_COUNT; scan_index++) {
        if (GAME_STATE->items[scan_index].kind == kind &&
            GAME_STATE->items[scan_index].subtype == subtype) {
            queue_lesson(body, actor, topic);
            break;
        }
    }
}

static __inline__ void check_attack_lesson(ActorRecord *body, ActorRecord *actor) {
    if (kewne_talk_state(body) != KEWNE_TALK_NONE || lesson_was_queued(body, KEWNE_TOLD_ATTACK)) {
        return;
    }

    /* The wake check can clear the saved target. Look again for the attack lesson. */
    if (kewne_event_pulunpa_node == NULL) {
        kewne_event_pulunpa_node = find_pulunpa_in_ring(actor);
    }

    if (kewne_event_pulunpa_node != NULL) {
        SpriteFrameState *pulunpa_sprite = kewne_event_pulunpa_node->sprite;

        if (abs(reference_tile_object.tile_x - pulunpa_sprite->tile_x) < ATTACK_LESSON_LIMIT &&
            abs(reference_tile_object.tile_y - pulunpa_sprite->tile_y) < ATTACK_LESSON_LIMIT) {
            queue_lesson_if_centered(body, actor, KEWNE_TOLD_ATTACK);
        }
    }
}

static __inline__ void update_kewne_tutorial(ActorRecord *body, ObjectPosition *motion,
                                             SpriteFrameState *sprite, ActorRecord *actor) {
    u16 opposite_direction[DIRECTION_COUNT] = { 4, 5, 6, 7, 0, 1, 2, 3 };
    GameWork *game_work = &g_game_work;

    update_kewne_conversation(body, motion, sprite, actor, opposite_direction);
    update_pulunpa_sleep(body);

    /* Start a new script only at a tile centre, outside playback and move selection. */
    if ((system_update_flags & LOG_PLAYBACK) ||
        kewne_talk_state(body) != KEWNE_TALK_NONE ||
        (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) ||
        has_pending_actor_or_turn_action(actor) != 0 ||
        !player_centered_x() || !player_centered_y() ||
        dungeon_player_actor->actor.action_id == PLAYER_STATE_MENU ||
        dungeon_player_actor->actor.action_id == PLAYER_STATE_LIFT ||
        (actor->creature.state_flags & ACTOR_LIFTED)) {
        return;
    }

    /* Queue the introduction once and look for the Pulunpa in the actor ring. */
    if (!body->tail.scratch.kewne_uncached.event_started &&
        !(system_update_flags & LOG_PLAYBACK)) {
        s32 direction;

        body->tail.scratch.kewne_uncached.event_started = 1;
        queue_pool_service_script(kewne_uncached_one_shot_script);
        actor->creature.pending_turn_updates = 0;
        body->action_phase = 0;
        body->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_FACES_PLAYER;

        direction = get_direction_to_player(motion);
        actor->creature.facing = direction << DIRECTION_SHIFT;
        if (dungeon_player_actor->actor.action_id == ACTOR_STATE_NO_OP) {
            dungeon_player_actor->actor.creature.facing =
                opposite_direction[direction & DIRECTION_MASK] << DIRECTION_SHIFT;
        }
        kewne_event_pulunpa_node = find_pulunpa_in_ring(actor);
    }

    /* Each topic rechecks the talk state. A queued lesson blocks the remaining topics. */
    check_control_lessons(body, actor, game_work);

    /* Search in lesson order, regardless of where each item sits in the inventory. */
    check_inventory_lesson(body, actor, ITEM_KIND_SWORD, ITEM_COPPER_SWORD, KEWNE_TOLD_EQUIP);
    check_inventory_lesson(body, actor, ITEM_KIND_EGG, MONSTER_PULUNPA, KEWNE_TOLD_EGG);
    check_inventory_lesson(body, actor, ITEM_KIND_BALL, ITEM_FIRE_BALL, KEWNE_TOLD_BALL);

    /* Check the fixed locations before testing proximity to the Pulunpa. */
    check_tile_only_lesson(body, actor, KEWNE_TOLD_TRAPS);
    check_tile_only_lesson(body, actor, KEWNE_TOLD_HEIGHT);
    check_tile_only_lesson(body, actor, KEWNE_TOLD_CAMERA);
    check_tile_only_lesson(body, actor, KEWNE_TOLD_MAP);
    check_tile_only_lesson(body, actor, KEWNE_TOLD_FOOD);
    check_attack_lesson(body, actor);
}

/* Only the idle frame table drives the bob. Other animations still use the hover band. */
static __inline__ void update_kewne_hover(ActorRecord *body, const SpriteFrameState *sprite) {
    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
        sprite->frameTable == kewne_uncached_idle_direction_frames) {
        if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
            body->action_count = 0;
            body->action_work.height = 0;
        }

        if (sprite->frame_index >= SMALL_BOB_FIRST_FRAME &&
            sprite->frame_index <= SMALL_BOB_LAST_FRAME) {
            body->action_work.height +=
                rsin(body->action_count++ * KEWNE_BOB_ANGLE_STEP) << SMALL_BOB_SHIFT;
        } else {
            body->action_work.height +=
                rsin(body->action_count++ * KEWNE_BOB_ANGLE_STEP) << LARGE_BOB_SHIFT;
        }
    }

    if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
        if (body->height_offset.parts.high > HOVER_HEIGHT) {
            body->height_offset.parts.high -= HOVER_STEP;
        } else if (body->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
            body->height_offset.parts.high += HOVER_STEP;
        }
    }
}

/* Fold the accumulated bob into the height offset before checking for a landing. */
static __inline__ void clear_bob_and_check_landing(ActorRecord *body, ObjectPosition *motion,
                                                   ActorRecord *actor) {
    s32 bob_offset = body->action_work.height;

    body->action_count = 0;
    body->action_work.height = 0;
    body->height_offset.value -= bob_offset;

    if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
        s16 ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            actor->creature.ground_height - HEIGHT_STEP) - actor->creature.ground_height;

        /* Heights grow downwards. Equality alone does not set ACTOR_GROUNDED. */
        if (ground_delta < body->height_offset.parts.high) {
            body->height_offset.parts.high = ground_delta;
            body->fall_ticks = 0;
            motion->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
        }
    }
}

static __inline__ void update_kewne_motion_and_sprite(ActorRecord *body, ObjectPosition *motion,
                                                      SpriteFrameState *sprite,
                                                      ActorRecord *actor) {
    s16 view_direction;

    /* Add velocity even while offscreen. Hovering suppresses the increase from gravity. */
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(actor->creature.state_flags & ACTOR_HOVERING) && !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += motion->velocity_z.v;

    /* Keep the frame index when turning the sprite relative to the camera. */
    view_direction = VIEW_DIRECTION(actor->creature.facing);
    if (body->sprite_direction != view_direction) {
        u8 *facing_frames = sprite->frameTable;

        set_sprite_group_frame(sprite, facing_frames[view_direction], sprite->frame_index);
        body->sprite_direction = view_direction;
    }
    if (dir_sprite_flag[view_direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }

    /* On screen, paralysis skips the animation step and cancels hovering. */
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
        }

        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        if (actor->creature.state_flags & ACTOR_HOVERING) {
            update_kewne_hover(body, sprite);
        } else {
            clear_bob_and_check_landing(body, motion, actor);
        }
    } else {
        /* Offscreen, report the animation flags without advancing frames here. */
        if (sprite->flags & SPRITE_ANIM_PAUSED) {
            sprite->flags &= ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        if (!(actor->creature.state_flags & ACTOR_HOVERING)) {
            clear_bob_and_check_landing(body, motion, actor);
        } else {
            update_kewne_hover(body, sprite);
        }
    }

    /* Preserve world height when changing the ground reference to the tile centre. */
    if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
        s16 ground_height;

        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(
            tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            actor->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - ground_height;
            actor->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i = actor->creature.ground_height + body->height_offset.parts.high
                    - body->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

/* Queues scripts for player actions and tile triggers, then updates actor callbacks, motion, and
 * animation. */
void update_actor_scripts_and_motion(ActorRecord *body, ObjectPosition *motion,
                                     SpriteFrameState *sprite) {
    /* The callbacks take Kewne as both the action body and the actor taking the turn. */
    ActorRecord *actor = body;
    s16 previous_turn_updates;

    update_kewne_tutorial(body, motion, sprite, actor);

    /* A conversation can start or end this frame. Set the menu block afterwards. */
    if (kewne_talk_state(body) != KEWNE_TALK_NONE) {
        dungeon_floor_flags |= FLOOR_MENU_BLOCKED;
    } else {
        dungeon_floor_flags &= ~FLOOR_MENU_BLOCKED;
    }

    /* During move selection, run only the normal dispatcher or close the path choice. */
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        if (body->action_callback.handler == dispatch_kewne_uncached_actions) {
            body->action_callback.handler(body, motion, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    /* When motion is held, the lifecycle update handles the sprite and returns nonzero. */
    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, actor) != 0) {
        return;
    }

    /* The handler can change the action ID. Use the resulting ID for the second callback. */
    if (body->action_callback.handler != NULL) {
        body->action_callback.handler(body, motion, sprite, actor);
    }
    kewne_uncached_callbacks[body->action_id](body, motion, sprite, actor);

    /* A change in the pending turn count calls for another tile check. */
    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, sprite, actor);
    }

    update_kewne_motion_and_sprite(body, motion, sprite, actor);
}
