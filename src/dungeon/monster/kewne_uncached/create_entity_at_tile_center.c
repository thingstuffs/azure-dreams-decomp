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
    ObjectNodeHeader *parent;
    SpriteFrameState *tile_state;
    ObjectPosition *position;
    ActorRecord *entity;

    entity = NULL;
    parent = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (parent != NULL) {
        if (active_action_object == 0) {
            active_action_object = parent;
        }
        entity = NODE_BODY(parent);
        parent->update_callback = update_actor_scripts_and_motion;
        entity->creature.species = MONSTER_KEWNE_FIRST_VISIT;
        register_node(parent, project_sprite_chain);
        tile_state = parent->sprite;
        position = parent->position;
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
        initialize_actor_sprite_and_animation(parent, position, tile_state, spawn_flags);
        entity->action_id = ACTOR_STATE_NONE;
        entity->route_room = -1;
        entity->action_callback.handler = dispatch_kewne_uncached_actions;
        entity->height_offset.parts.high = HOVER_HEIGHT;
        entity->creature.species = MONSTER_KEWNE_FIRST_VISIT;
        entity->creature.state_flags |= ACTOR_HOVERING;
        try_move_actor_to_valid_position(entity, position, tile_state, entity);
    }
    return entity;
}

/* Queues scripts for player actions and tile triggers, then updates actor callbacks, motion, and
 * animation. */
void update_actor_scripts_and_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorRecord *entity = actor;
    u16 facing_map[8] = { 4, 5, 6, 7, 0, 1, 2, 3 };
    u16 *facing_lookup;
    GameWork *flag_base;
    ActorActionHandler update_actor;
    s16 ground_delta;
    s16 facing;
    s16 ground_height;
    s32 direction;
    s32 start_direction;
    s32 bob_offset;
    s32 scan_index;
    SpriteFrameState *tile;
    s16 previous_state;
    s16 sprite_facing;
    u16 sprite_flags;
    u8 action_state;
    u8 actor_kind;
    SpriteFrameState *nearby_tile;
    ActorRecord *facing_actor;

    flag_base = &g_game_work;
    facing_lookup = facing_map;
    if (kewne_previous_player_action_id != kewne_player_action_id) {
        kewne_previous_player_action_id = kewne_player_action_id;
    }
    if (kewne_player_action_id != dungeon_player_actor->action_id) {
        kewne_player_action_id = dungeon_player_actor->action_id;
    }
    action_state = actor->tail.scratch.kewne_uncached.event_state;
    if (action_state == KEWNE_TALK_FACES_PLAYER) {
        direction = get_direction_to_player(motion);
        actor->creature.facing = (direction << DIRECTION_SHIFT);
        if ((actor->tail.scratch.kewne_uncached.event_state == action_state)
            && (dungeon_player_actor->action_id == ACTOR_STATE_NO_OP)) {
            dungeon_player_actor->creature.facing =
                (facing_lookup[direction & DIRECTION_MASK] << DIRECTION_SHIFT);
        }
    }
    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_ENDS) {
        actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_NONE;
        try_move_actor_to_valid_position(actor, motion, sprite, entity);
    }
    if (actor->tail.scratch.kewne_uncached.event_state != KEWNE_TALK_NONE) {
        update_actor_status_and_mp(entity);
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
    }
    if ((reference_tile_object.tile_x == 0x36 && reference_tile_object.tile_y == 0x25) ||
        (reference_tile_object.tile_x == 0x37 && reference_tile_object.tile_y == 0x25)) {
        actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_PULUNPA_AWAKE;
    }
    if (!(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_PULUNPA_AWAKE)) {
        if (kewne_event_pulunpa_node != NULL) {
            set_or_clear_actor_status_slot(NODE_BODY(kewne_event_pulunpa_node), STATUS_SLEEP, 0xA);
        }
    } else {
        if (kewne_event_pulunpa_node != NULL) {
            end_actor_status_effects(NODE_BODY(kewne_event_pulunpa_node), STATUS_SLEEP);
            kewne_event_pulunpa_node = NULL;
        }
    }
    if (!(system_update_flags & LOG_PLAYBACK)) {
        if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE) {
            if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && has_pending_actor_or_turn_action(entity) == 0
                && tile_center(reference_tile_object.tile_x) == view_reference_entity.x.w.i
                && tile_center(reference_tile_object.tile_y) == view_reference_entity.y.w.i) {
                actor_kind = dungeon_player_actor->action_id;
                if ((actor_kind != PLAYER_STATE_MENU) && (actor_kind != PLAYER_STATE_LIFT) && !(entity->creature.state_flags & ACTOR_LIFTED)) {
                    if ((actor->tail.scratch.kewne_uncached.event_started == 0) && !(system_update_flags & LOG_PLAYBACK)) {
                        actor->tail.scratch.kewne_uncached.event_started = 1;
                        queue_pool_service_script(kewne_uncached_one_shot_script);
                        entity->creature.pending_turn_updates = 0;
                        actor->action_phase = 0;
                        actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_FACES_PLAYER;
                        start_direction = get_direction_to_player(motion);
                        facing_actor = dungeon_player_actor;
                        entity->creature.facing = (start_direction << DIRECTION_SHIFT);
                        if (facing_actor->action_id == ACTOR_STATE_NO_OP) {
                            facing_actor->creature.facing = (facing_map[start_direction & DIRECTION_MASK] << DIRECTION_SHIFT);
                        }
                        kewne_event_pulunpa_node = find_pulunpa_in_ring(entity);
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_LIFT)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x19 && tile->tile_y == 0x5) || (tile->tile_x == 0x19 && tile->tile_y == 0x6))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_lift_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_LIFT;
                        }
                        if (dungeon_player_actor->action_id != PLAYER_STATE_MENU && dungeon_player_actor->action_id != PLAYER_STATE_LIFT
                            && (kewne_previous_player_action_id == PLAYER_STATE_LIFT || kewne_previous_player_action_id == PLAYER_STATE_PUT_DOWN || kewne_previous_player_action_id == PLAYER_STATE_THROW
                                || kewne_player_action_id == PLAYER_STATE_LIFT || kewne_player_action_id == PLAYER_STATE_PUT_DOWN || kewne_player_action_id == PLAYER_STATE_THROW)) {
                            queue_pool_service_script(kewne_explains_lift_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_LIFT;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_WAIT)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x2D && tile->tile_y == 0x2B) || (tile->tile_x == 0x2D && tile->tile_y == 0x2C))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_wait_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_WAIT;
                        }
                        if (dungeon_player_actor->action_id == PLAYER_STATE_WAIT_TURN) {
                            queue_pool_service_script(kewne_explains_wait_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_WAIT;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_ABILITIES)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0xB) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0xB))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_abilities_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_ABILITIES;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_COMMANDS)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0x12))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_commands_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_COMMANDS;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_RUN)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x7 && tile->tile_y == 0x1D) ||
                             (tile->tile_x == 0x8 && tile->tile_y == 0x1D))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_run_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_RUN;
                        }
                        if (dungeon_player_actor->action_id != PLAYER_STATE_MENU && (flag_base->pressed_buttons & PAD_CIRCLE)) {
                            queue_pool_service_script(kewne_explains_run_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_RUN;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_TURN)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1E && tile->tile_y == 0x29) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x29) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x29))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_turn_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_TURN;
                        }
                        if (dungeon_player_actor->action_id != PLAYER_STATE_MENU && (flag_base->buttons & PAD_TRIANGLE)) {
                            queue_pool_service_script(kewne_explains_turn_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_TURN;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_EQUIP)) {
                        if (dungeon_player_actor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < CARRIED_ITEM_COUNT; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_SWORD && GAME_STATE->items[scan_index].subtype == ITEM_COPPER_SWORD) {
                                    queue_pool_service_script(kewne_explains_equip_script);
                                    entity->creature.pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                                    actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_EQUIP;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_EGG)) {
                        if (dungeon_player_actor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < CARRIED_ITEM_COUNT; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_EGG && GAME_STATE->items[scan_index].subtype == MONSTER_PULUNPA) {
                                    queue_pool_service_script(kewne_explains_egg_script);
                                    entity->creature.pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                                    actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_EGG;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_BALL)) {
                        if (dungeon_player_actor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < CARRIED_ITEM_COUNT; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_BALL && GAME_STATE->items[scan_index].subtype == ITEM_FIRE_BALL) {
                                    queue_pool_service_script(kewne_explains_ball_script);
                                    entity->creature.pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                                    actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_BALL;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_TRAPS)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1C && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1D && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1E && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x21 && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x22 && tile->tile_y == 0x16))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_traps_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_TRAPS;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_HEIGHT)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0x20) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0x20))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_height_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_HEIGHT;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_CAMERA)) {
                        if (((reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x3) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x4) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x5) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x6) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x7) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x8))
                            && tile_center(reference_tile_object.tile_x) == view_reference_entity.x.w.i
                            && tile_center(reference_tile_object.tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_camera_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_CAMERA;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_MAP)) {
                        if (((reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x1F && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x20 && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x2D) ||
                             (reference_tile_object.tile_x == 0x1F && reference_tile_object.tile_y == 0x2D) ||
                             (reference_tile_object.tile_x == 0x20 && reference_tile_object.tile_y == 0x2D))
                            && tile_center(reference_tile_object.tile_x) == view_reference_entity.x.w.i
                            && tile_center(reference_tile_object.tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_map_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_MAP;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_FOOD)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1C && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1D && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1E && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x21 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x22 && tile->tile_y == 0x12))
                            && tile_center(tile->tile_x) == view_reference_entity.x.w.i
                            && tile_center(tile->tile_y) == view_reference_entity.y.w.i) {
                            queue_pool_service_script(kewne_explains_food_script);
                            entity->creature.pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                            actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_FOOD;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == KEWNE_TALK_NONE && !(actor->tail.scratch.kewne_uncached.event_flags & KEWNE_TOLD_ATTACK)) {
                        if (kewne_event_pulunpa_node == NULL) {
                            kewne_event_pulunpa_node = find_pulunpa_in_ring(entity);
                        }
                        if (kewne_event_pulunpa_node != NULL) {
                            nearby_tile = kewne_event_pulunpa_node->sprite;
                            if (abs(reference_tile_object.tile_x - nearby_tile->tile_x) < 4
                                && abs(reference_tile_object.tile_y - nearby_tile->tile_y) < 4
                                && tile_center(reference_tile_object.tile_x) == view_reference_entity.x.w.i
                                && tile_center(reference_tile_object.tile_y) == view_reference_entity.y.w.i) {
                                queue_pool_service_script(kewne_uncached_near_pulunpa_script);
                                entity->creature.pending_turn_updates = 0;
                                actor->action_phase = 0;
                                actor->tail.scratch.kewne_uncached.event_state = KEWNE_TALK_RUNS;
                                actor->tail.scratch.kewne_uncached.event_flags |= KEWNE_TOLD_ATTACK;
                            }
                        }
                    }
                }
            }
        }
    }
    if (actor->tail.scratch.kewne_uncached.event_state != KEWNE_TALK_NONE) {
        dungeon_floor_flags |= FLOOR_MENU_BLOCKED;
    } else {
        dungeon_floor_flags &= ~FLOOR_MENU_BLOCKED;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        if (actor->action_callback.handler == dispatch_kewne_uncached_actions) {
            actor->action_callback.handler(actor, motion, sprite, entity);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    previous_state = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, entity) == 0) {
        update_actor = actor->action_callback.handler;
        if (update_actor != NULL) {
            update_actor(actor, motion, sprite, entity);
        }
        kewne_uncached_callbacks[actor->action_id](actor, motion, sprite, entity);
        if (previous_state != entity->creature.pending_turn_updates) {
            try_move_actor_to_valid_position(actor, motion, sprite, entity);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (!(entity->creature.state_flags & ACTOR_HOVERING) && !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
            motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
            actor->fall_ticks++;
        } else {
            actor->fall_ticks = 0;
        }
        actor->height_offset.value += motion->velocity_z.v;
        facing = VIEW_DIRECTION(entity->creature.facing);
        sprite_facing = facing;
        if (actor->sprite_direction != sprite_facing) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, facing_frames[sprite_facing],
                sprite->frame_index);
            actor->sprite_direction = facing;
        }
        if (dir_sprite_flag[sprite_facing] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            apply_actor_status_tint(entity->creature.state_flags, &sprite->color);
            if (!(entity->creature.state_flags & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                entity->creature.state_flags &= ~ACTOR_HOVERING;
            }
            entity->creature.state_flags &= ~ACTOR_GROUNDED;
            if (entity->creature.state_flags & ACTOR_HOVERING) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)
                    && (sprite->frameTable == &kewne_uncached_idle_direction_frames)) {
                    if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                        actor->action_count = 0;
                        actor->action_work.height = 0;
                    }
                    if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
                        actor->action_work.height += rsin(actor->action_count++ * 0xAA) << 5;
                    } else {
                        actor->action_work.height += rsin(actor->action_count++ * 0xAA) << 6;
                    }
                }
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    if (actor->height_offset.parts.high > HOVER_HEIGHT) {
                        actor->height_offset.parts.high -= HOVER_STEP;
                    } else if (actor->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
                        actor->height_offset.parts.high += HOVER_STEP;
                    }
                }
            } else {
                s16 landing_delta;
                s32 landing_offset;

                landing_offset = actor->action_work.height;
                actor->action_count = 0;
                actor->action_work.height = 0;
                actor->height_offset.value -= landing_offset;
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    landing_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        entity->creature.ground_height - HEIGHT_STEP)
                        - entity->creature.ground_height;
                    if (landing_delta < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = landing_delta;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        entity->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }

            }
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
            entity->creature.state_flags &= ~ACTOR_GROUNDED;
            if (!(entity->creature.state_flags & ACTOR_HOVERING)) {
                bob_offset = actor->action_work.height;
                actor->action_count = 0;
                actor->action_work.height = 0;
                actor->height_offset.value -= bob_offset;
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        entity->creature.ground_height - HEIGHT_STEP)
                        - entity->creature.ground_height;
                    if (ground_delta < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = ground_delta;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        entity->creature.state_flags |= ACTOR_GROUNDED;
                    }
                }
            } else {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)
                    && (sprite->frameTable == &kewne_uncached_idle_direction_frames)) {
                    if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                        actor->action_count = 0;
                        actor->action_work.height = 0;
                    }
                    if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
                        actor->action_work.height += rsin(actor->action_count++ * 0xAA) << 5;
                    } else {
                        actor->action_work.height += rsin(actor->action_count++ * 0xAA) << 6;
                    }
                }
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    if (actor->height_offset.parts.high > HOVER_HEIGHT) {
                        actor->height_offset.parts.high -= HOVER_STEP;
                    } else if (actor->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
                        actor->height_offset.parts.high += HOVER_STEP;
                    }
                }
            }
        }
        if (entity->creature.state_flags & ACTOR_REFRESH_GROUND) {
            entity->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                entity->creature.ground_height - HEIGHT_STEP);
            if (ground_height < TERRAIN_NO_FLOOR) {
                actor->height_offset.parts.high += entity->creature.ground_height - ground_height;
                entity->creature.ground_height = ground_height;
            }
        }
        motion->z.w.i = entity->creature.ground_height + actor->height_offset.parts.high - actor->action_work.parts.high;
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
