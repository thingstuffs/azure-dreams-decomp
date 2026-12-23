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

/* Creates the actor at a tile center and installs its script, movement, and animation callbacks. */
void *create_kewne_actor_at_tile(s16 entity_id, s16 tile_x, u16 tile_y, u16 spawn_height) {
    ObjectNodeHeader *parent;
    SpriteFrameState *tile_state;
    ObjectPosition *position;
    ActorRecord *entity;

    entity = NULL;
    parent = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (parent != NULL) {
        if (active_action_object == 0) {
            active_action_object = parent;
        }
        entity = NODE_BODY(parent);
        parent->update_callback = update_actor_scripts_and_motion;
        entity->species = 0x39;
        register_node(parent, project_sprite_chain);
        tile_state = parent->sprite;
        position = parent->position;
        tile_state->tile_x = tile_x;
        tile_state->tile_y = tile_y;
        tile_state->frameTable = kewne_uncached_frame_set_1;
        position->x.w.i = (tile_state->tile_x << 6) + TILE_SIZE / 2;
        position->y.w.i = (tile_state->tile_y << 6) + TILE_SIZE / 2;
        position->z.w.i = spawn_height;
        entity->facing = (get_direction_toward_target_position(position) << 9);
        entity->species = 2;
        entity->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
        entity->flags1C |= ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER;
        initialize_actor_sprite_and_animation(parent, position, tile_state, entity_id);
        entity->action_id = ACTOR_STATE_NONE;
        entity->route_room = -1;
        entity->action_callback.handler = dispatch_kewne_uncached_actions;
        entity->height_offset.parts.high = -0x20;
        entity->species = 0x39;
        entity->flags1C |= ACTOR_HOVERING;
        try_move_actor_to_valid_position(entity, position, tile_state, entity);
    }
    return entity;
}

/* Queues scripts for player actions and tile triggers, then updates actor callbacks, motion, and
 * animation. */
void update_actor_scripts_and_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    KewneFacingRemap facing_map;
    ActorRecord *entity;
    u16 *facing_lookup;
    GameWork *flag_base;
    ActorActionHandler update_actor;
    s16 ground_delta;
    s16 facing;
    s16 ground_height;
    s32 velocity_x;
    s32 velocity_y;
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

    entity = actor;
    facing_map = kewne_uncached_anchor_facing_remap;
    flag_base = &g_game_work;
    facing_lookup = facing_map.directions;
    if (prev_script_motion_phase != script_motion_phase) {
        prev_script_motion_phase = script_motion_phase;
    }
    if (script_motion_phase != dungeon_actor_ring_anchor->action_id) {
        script_motion_phase = dungeon_actor_ring_anchor->action_id;
    }
    action_state = actor->tail.scratch.kewne_uncached.event_state;
    if (action_state == 2) {
        direction = get_direction_toward_target_position(motion);
        actor->facing = (direction << 9);
        if ((actor->tail.scratch.kewne_uncached.event_state == action_state)
            && (dungeon_actor_ring_anchor->action_id == ACTOR_STATE_NO_OP)) {
            dungeon_actor_ring_anchor->facing =
                (facing_lookup[direction & 7] << 9);
        }
    }
    if (actor->tail.scratch.kewne_uncached.event_state == 3) {
        actor->tail.scratch.kewne_uncached.event_state = 0;
        try_move_actor_to_valid_position(actor, motion, sprite, entity);
    }
    if (actor->tail.scratch.kewne_uncached.event_state != 0) {
        update_actor_status_and_mp(entity);
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            entity->movement_queue_state &= PATH_LENGTH_MASK;
        }
    }
    if ((reference_tile_object.tile_x == 0x36 && reference_tile_object.tile_y == 0x25) ||
        (reference_tile_object.tile_x == 0x37 && reference_tile_object.tile_y == 0x25)) {
        actor->tail.scratch.kewne_uncached.event_flags |= 0x20000;
    }
    if (!(actor->tail.scratch.kewne_uncached.event_flags & 0x20000)) {
        if (scripted_status_target != NULL) {
            set_or_clear_actor_status_slot(NODE_BODY(scripted_status_target), STATUS_SLEEP, 0xA);
        }
    } else {
        if (scripted_status_target != NULL) {
            clear_slots_of_type(NODE_BODY(scripted_status_target), STATUS_SLEEP);
            scripted_status_target = NULL;
        }
    }
    if (!(system_update_flags & LOG_PLAYBACK)) {
        if (actor->tail.scratch.kewne_uncached.event_state == 0) {
            if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && has_pending_actor_or_turn_action(entity) == 0
                && reference_tile_object.tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                && reference_tile_object.tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                actor_kind = dungeon_actor_ring_anchor->action_id;
                if ((actor_kind != PLAYER_STATE_MENU) && (actor_kind != PLAYER_STATE_LIFT) && !(entity->flags1C & ACTOR_LIFTED)) {
                    if ((actor->tail.scratch.kewne_uncached.event_started == 0) && !(system_update_flags & LOG_PLAYBACK)) {
                        actor->tail.scratch.kewne_uncached.event_started = 1;
                        queue_pool_service_script(&kewne_uncached_one_shot_script);
                        entity->pending_turn_updates = 0;
                        actor->action_phase = 0;
                        actor->tail.scratch.kewne_uncached.event_state = 2;
                        start_direction = get_direction_toward_target_position(motion);
                        facing_actor = dungeon_actor_ring_anchor;
                        entity->facing = (start_direction << 9);
                        if (facing_actor->action_id == ACTOR_STATE_NO_OP) {
                            facing_actor->facing = (facing_map.directions[start_direction & 7] << 9);
                        }
                        scripted_status_target = find_pulunpa_in_ring(entity);
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x20)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x19 && tile->tile_y == 0x5) || (tile->tile_x == 0x19 && tile->tile_y == 0x6))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_5_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x20;
                        }
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_MENU && dungeon_actor_ring_anchor->action_id != PLAYER_STATE_LIFT
                            && (prev_script_motion_phase == PLAYER_STATE_LIFT || prev_script_motion_phase == PLAYER_STATE_PUT_DOWN || prev_script_motion_phase == PLAYER_STATE_THROW
                                || script_motion_phase == PLAYER_STATE_LIFT || script_motion_phase == PLAYER_STATE_PUT_DOWN || script_motion_phase == PLAYER_STATE_THROW)) {
                            queue_pool_service_script(&kewne_script_flag_bit_5_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x20;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x4000)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x2D && tile->tile_y == 0x2B) || (tile->tile_x == 0x2D && tile->tile_y == 0x2C))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_14_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x4000;
                        }
                        if (dungeon_actor_ring_anchor->action_id == PLAYER_STATE_WAIT_TURN) {
                            queue_pool_service_script(&kewne_script_flag_bit_14_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x4000;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x200)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0xB) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0xB))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_9_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x200;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x8000)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0x12))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_15_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x8000;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 2)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x7 && tile->tile_y == 0x1D) ||
                             (tile->tile_x == 0x8 && tile->tile_y == 0x1D))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_spawn_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 2;
                        }
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_MENU && (flag_base->pressed_buttons & PAD_CIRCLE)) {
                            queue_pool_service_script(&kewne_spawn_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 2;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 4)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1E && tile->tile_y == 0x29) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x29) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x29))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_2_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 4;
                        }
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_MENU && (flag_base->buttons & PAD_TRIANGLE)) {
                            queue_pool_service_script(&kewne_script_flag_bit_2_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 4;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x10)) {
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < 0x14; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_SWORD && GAME_STATE->items[scan_index].subtype == 2) {
                                    queue_pool_service_script(&kewne_script_flag_bit_4_pool_script);
                                    entity->pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = 1;
                                    actor->tail.scratch.kewne_uncached.event_flags |= 0x10;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x80)) {
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < 0x14; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_EGG && GAME_STATE->items[scan_index].subtype == 0x15) {
                                    queue_pool_service_script(&kewne_script_flag_bit_7_pool_script);
                                    entity->pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = 1;
                                    actor->tail.scratch.kewne_uncached.event_flags |= 0x80;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x100)) {
                        if (dungeon_actor_ring_anchor->action_id != PLAYER_STATE_PICKUP) {
                            for (scan_index = 0; scan_index < 0x14; scan_index++) {
                                if (GAME_STATE->items[scan_index].kind == ITEM_KIND_BALL && GAME_STATE->items[scan_index].subtype == 1) {
                                    queue_pool_service_script(&kewne_script_flag_bit_8_pool_script);
                                    entity->pending_turn_updates = 0;
                                    actor->action_phase = 0;
                                    actor->tail.scratch.kewne_uncached.event_state = 1;
                                    actor->tail.scratch.kewne_uncached.event_flags |= 0x100;
                                    break;
                                }
                            }
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x40)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1C && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1D && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1E && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x21 && tile->tile_y == 0x16) ||
                             (tile->tile_x == 0x22 && tile->tile_y == 0x16))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_6_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x40;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x400)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x36 && tile->tile_y == 0x20) ||
                             (tile->tile_x == 0x37 && tile->tile_y == 0x20))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_10_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x400;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x800)) {
                        if (((reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x3) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x4) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x5) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x6) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x7) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x8))
                            && reference_tile_object.tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && reference_tile_object.tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_11_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x800;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x1000)) {
                        if (((reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x1F && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x20 && reference_tile_object.tile_y == 0x2C) ||
                             (reference_tile_object.tile_x == 0x1E && reference_tile_object.tile_y == 0x2D) ||
                             (reference_tile_object.tile_x == 0x1F && reference_tile_object.tile_y == 0x2D) ||
                             (reference_tile_object.tile_x == 0x20 && reference_tile_object.tile_y == 0x2D))
                            && reference_tile_object.tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && reference_tile_object.tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_12_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x1000;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x2000)) {
                        tile = &reference_tile_object;
                        if (((tile->tile_x == 0x1C && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1D && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1E && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x1F && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x20 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x21 && tile->tile_y == 0x12) ||
                             (tile->tile_x == 0x22 && tile->tile_y == 0x12))
                            && tile->tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                            && tile->tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                            queue_pool_service_script(&kewne_script_flag_bit_13_pool_script);
                            entity->pending_turn_updates = 0;
                            actor->action_phase = 0;
                            actor->tail.scratch.kewne_uncached.event_state = 1;
                            actor->tail.scratch.kewne_uncached.event_flags |= 0x2000;
                        }
                    }
                    if (actor->tail.scratch.kewne_uncached.event_state == 0 && !(actor->tail.scratch.kewne_uncached.event_flags & 0x10000)) {
                        if (scripted_status_target == NULL) {
                            scripted_status_target = find_pulunpa_in_ring(entity);
                        }
                        if (scripted_status_target != NULL) {
                            nearby_tile = scripted_status_target->sprite;
                            if (abs(reference_tile_object.tile_x - nearby_tile->tile_x) < 4
                                && abs(reference_tile_object.tile_y - nearby_tile->tile_y) < 4
                                && reference_tile_object.tile_x * 64 + TILE_SIZE / 2 == view_reference_entity.x.w.i
                                && reference_tile_object.tile_y * 64 + TILE_SIZE / 2 == view_reference_entity.y.w.i) {
                                queue_pool_service_script(&kewne_uncached_near_pulunpa_script);
                                entity->pending_turn_updates = 0;
                                actor->action_phase = 0;
                                actor->tail.scratch.kewne_uncached.event_state = 1;
                                actor->tail.scratch.kewne_uncached.event_flags |= 0x10000;
                            }
                        }
                    }
                }
            }
        }
    }
    if (actor->tail.scratch.kewne_uncached.event_state != 0) {
        dungeon_floor_flags |= FLOOR_MENU_BLOCKED;
    } else {
        dungeon_floor_flags &= ~FLOOR_MENU_BLOCKED;
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        if (actor->action_callback.handler == dispatch_kewne_uncached_actions) {
            actor->action_callback.handler(actor, motion, sprite, entity);
            return;
        }
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    previous_state = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, entity) == 0) {
        update_actor = actor->action_callback.handler;
        if (update_actor != NULL) {
            update_actor(actor, motion, sprite, entity);
        }
        kewne_uncached_callbacks[actor->action_id](actor, motion, sprite, entity);
        if (previous_state != entity->pending_turn_updates) {
            try_move_actor_to_valid_position(actor, motion, sprite, entity);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (!(entity->flags1C & ACTOR_HOVERING) && !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
            motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
            actor->fall_ticks++;
        } else {
            actor->fall_ticks = 0;
        }
        actor->height_offset.value += motion->velocity_z.v;
        facing = VIEW_DIRECTION(entity->facing);
        sprite_facing = facing;
        if (actor->sprite_direction != sprite_facing) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite, facing_frames[sprite_facing],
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
            apply_monster_koyaw_data(entity->flags1C, &sprite->color);
            if (!(entity->flags1C & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                entity->flags1C &= ~ACTOR_HOVERING;
            }
            entity->flags1C &= ~ACTOR_GROUNDED;
            if (entity->flags1C & ACTOR_HOVERING) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)
                    && (sprite->frameTable == &kewne_uncached_frame_set_1)) {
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
                    if (actor->height_offset.parts.high >= -0x1F) {
                        actor->height_offset.parts.high -= 8;
                    } else if (actor->height_offset.parts.high < -0x28) {
                        actor->height_offset.parts.high += 8;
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
                        entity->ground_height - HEIGHT_STEP)
                        - entity->ground_height;
                    if (landing_delta < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = landing_delta;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        entity->flags1C |= ACTOR_GROUNDED;
                    }
                }
            
            }
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
            entity->flags1C &= ~ACTOR_GROUNDED;
            if (!(entity->flags1C & ACTOR_HOVERING)) {
                bob_offset = actor->action_work.height;
                actor->action_count = 0;
                actor->action_work.height = 0;
                actor->height_offset.value -= bob_offset;
                if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                    ground_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                        entity->ground_height - HEIGHT_STEP)
                        - entity->ground_height;
                    if (ground_delta < actor->height_offset.parts.high) {
                        actor->height_offset.parts.high = ground_delta;
                        actor->fall_ticks = 0;
                        motion->velocity_z.v = 0;
                        entity->flags1C |= ACTOR_GROUNDED;
                    }
                }
            } else {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)
                    && (sprite->frameTable == &kewne_uncached_frame_set_1)) {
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
                    if (actor->height_offset.parts.high >= -0x1F) {
                        actor->height_offset.parts.high -= 8;
                    } else if (actor->height_offset.parts.high < -0x28) {
                        actor->height_offset.parts.high += 8;
                    }
                }
            }
        }
        if (entity->flags1C & ACTOR_REFRESH_GROUND) {
            entity->flags1C &= ~ACTOR_REFRESH_GROUND;
            ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                entity->ground_height - HEIGHT_STEP);
            if (ground_height < TERRAIN_NO_FLOOR) {
                actor->height_offset.parts.high += entity->ground_height - ground_height;
                entity->ground_height = ground_height;
            }
        }
        motion->z.w.i = entity->ground_height + actor->height_offset.parts.high - actor->action_work.parts.high;
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
