#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
/* Kewne actor creation, script triggers, movement, and animation. */
#include "dungeon/monster/kewne_uncached/create_entity_at_tile_center.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "engine/object.h"
#include "dungeon/monster/kewne_uncached.h"
#include "dungeon/actor/state.h"

/* Creates the actor at a tile center and installs its script, movement, and animation callbacks. */
void *create_kewne_actor_at_tile(s16 entity_id, s16 tile_x, u16 tile_y, u16 height) {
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
        position->x.w.i = (s16)((tile_state->tile_x << 6) + 0x20);
        position->y.w.i = (s16)((tile_state->tile_y << 6) + 0x20);
        position->z.w.i = height;
        entity->facing = (get_direction_toward_target_position(position) << 9);
        entity->species = 2;
        entity->flags14 |= ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER;
        entity->flags1C |= 0x6000;
        initialize_actor_sprite_and_animation(parent, position, tile_state, entity_id);
        entity->action_id = 0xFF;
        entity->route_room = -1;
        entity->unk_8C.handler = dispatch_kewne_uncached_actions;
        entity->height_offset.parts.high = -0x20;
        entity->species = 0x39;
        entity->flags1C |= 0x40000;
        try_move_actor_to_valid_position(entity, position, tile_state, entity);
    }
    return entity;
}

/* Queues scripts for player actions and tile triggers, then updates actor callbacks, motion, and
 * animation. */
void update_actor_scripts_and_motion(ActorRecord *actor_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in) {
    KewneFacingRemap facing_map;
    KewneFacingRemap *facing_map_src;
    SpriteFrameState *sprite = sprite_in;
    ActorRecord *entity;
    u16 *facing_lookup;
    s32 tail_value;
    s32 tail_acc;
    GameWork *flag_base;
    SpriteFrameState *event_0;
    ObjectPosition *position_0;
    SpriteFrameState *event_1;
    SpriteFrameState *event_2;
    SpriteFrameState *event_3;
    ObjectPosition *position_3;
    SpriteFrameState *event_4;
    ObjectPosition *position_4;
    SpriteFrameState *event_5;
    SpriteFrameState *event_6;
    SpriteFrameState *event_7;
    ObjectPosition *position_7;
    SpriteFrameState *event_8;
    ObjectPosition *position_8;
    SpriteFrameState *event_9;
    ObjectPosition *position_9;
    SpriteFrameState *event_10;
    SpriteFrameState *event_11;
    ObjectPosition *position_11;
    ActorActionHandler update_actor;
    ActorActionHandler update_special;
    SpriteFrameState *nearby_event;
    GameState *scan_10;
    GameState *scan_80;
    GameState *scan_100;
    s32 height;
    s32 ground_delta;
    s16 facing;
    s16 ground_height;
    s32 event_x;
    ObjectNodeHeader *target_node;
    s32 velocity_x;
    s32 event_y;
    s32 velocity_y;
    s32 direction;
    s32 start_direction;
    s32 bob_offset;
    s32 entity_flags;
    s32 moving_flags;
    s32 fixed_entity_flags;
    s32 scan_index_10;
    s32 scan_index_80;
    s32 scan_index_100;
    s32 scan_kind;
    s32 scan_group;
    s32 clear_flags;
    s32 motion_x;
    s32 motion_y;
    s32 distance_x;
    s32 distance_y;
    s32 scaled_x;
    s32 event_x_1;
    s32 event_x_2;
    s32 event_x_3;
    s32 event_x_4;
    s32 event_x_5;
    s32 event_x_6;
    s32 event_x_7;
    s32 event_x_8;
    s32 event_x_9;
    s32 final_tail_value;
    s32 fixed_flags;
    s16 previous_state;
    s16 sprite_facing;
    u16 fixed_bob_phase;
    u16 fixed_bob_phase_wide;
    u16 sprite_flags;
    u16 first_flags;
    u16 bob_phase;
    u16 bob_phase_wide;
    u8 action_state;
    u8 scan_type;
    u8 actor_kind;
    u8 current_kind;
    SpriteFrameState *nearby_tile;
    ActorRecord *facing_actor;

    facing_map_src = &kewne_uncached_anchor_facing_remap;
    entity = actor_in;
    facing_map = *facing_map_src;
    flag_base = &g_game_work;
    facing_lookup = facing_map.directions;
    if (prev_script_motion_phase != script_motion_phase) {
        prev_script_motion_phase = script_motion_phase;
    }
    if (script_motion_phase != dungeon_actor_ring_anchor->action_id) {
        script_motion_phase = dungeon_actor_ring_anchor->action_id;
    }
    action_state = actor_in->tail.scratch.kewne_uncached.event_state;
    if (action_state == 2) {
        direction = get_direction_toward_target_position(motion_in);
        actor_in->facing = (direction << 9);
        if ((actor_in->tail.scratch.kewne_uncached.event_state == action_state)
            && (dungeon_actor_ring_anchor->action_id == 0xE)) {
            dungeon_actor_ring_anchor->facing =
                (facing_lookup[direction & 7] << 9);
        }
    }
    if (actor_in->tail.scratch.kewne_uncached.event_state == 3) {
        actor_in->tail.scratch.kewne_uncached.event_state = 0U;
        try_move_actor_to_valid_position(actor_in, motion_in, sprite, entity);
    }
    if (actor_in->tail.scratch.kewne_uncached.event_state != 0) {
        update_actor_status_and_mp(entity);
        if (g_dungeon_status.flags & 0x2000) {
            entity->movement_queue_state = entity->movement_queue_state & 0x7F;
        }
    }
    if ((u32) (reference_tile_position_alias - 0x2536) < 2U) {
        actor_in->tail.scratch.kewne_uncached.event_flags = (actor_in->tail.scratch.kewne_uncached.event_flags | 0x20000);
    }
    if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x20000)) {
        if (scripted_status_target != NULL) {
            set_or_clear_actor_status_slot(NODE_BODY(scripted_status_target), STATUS_SLEEP, 0xA);
        }
    } else {
        target_node = scripted_status_target;
        if (target_node != 0) {
            clear_slots_of_type(NODE_BODY(target_node), STATUS_SLEEP);
            scripted_status_target = NULL;
        }
    }
    if (!(system_update_flags & 1)) {
        if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
            if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_actor_or_turn_action(entity) << 0x10) == 0)
                && (event_0 = &reference_tile_object, position_0 = &view_reference_entity,
                    (((event_0->tile_x << 6) + 0x20) == position_0->x.w.i))
                && (((event_0->tile_y << 6) + 0x20) == position_0->y.w.i)) {
                actor_kind = dungeon_actor_ring_anchor->action_id;
                if ((actor_kind != 0x19) && (actor_kind != 0x1B) && !(entity->flags1C & ACTOR_LIFTED)) {
                    if ((actor_in->tail.scratch.kewne_uncached.event_started == 0) && !(system_update_flags & 1)) {
                        actor_in->tail.scratch.kewne_uncached.event_started = 1U;
                        queue_pool_service_script(&kewne_uncached_one_shot_script);
                        entity->pending_turn_updates = 0U;
                        actor_in->action_phase = 0;
                        actor_in->tail.scratch.kewne_uncached.event_state = 2U;
                        start_direction = get_direction_toward_target_position(motion_in);
                        facing_actor = dungeon_actor_ring_anchor;
                        entity->facing = (start_direction << 9);
                        if (facing_actor->action_id == 0xE) {
                            facing_actor->facing = (facing_map.directions[start_direction & 7] << 9);
                        }
                        scripted_status_target = find_pulunpa_in_ring(entity);
                    }
                    if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                        if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x20)) {
                            event_1 = &reference_tile_object;
                            if ((SPRITE_TILE_PAIR(event_1) == 0x519)
                                || (SPRITE_TILE_PAIR(event_1) == 0x619)) {
                                event_x_1 = event_1->tile_x;
                                if (((event_x_1 <<= 6) + 0x20) == view_reference_entity.x.w.i) {
                                    if (((event_1->tile_y << 6) + 0x20) == view_reference_entity.y.w.i) {
                                        queue_pool_service_script(&kewne_script_flag_bit_5_pool_script);
                                        entity->pending_turn_updates = 0U;
                                        actor_in->action_phase = 0;
                                        actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                        actor_in->tail.scratch.kewne_uncached.event_flags =
                                            (actor_in->tail.scratch.kewne_uncached.event_flags | 0x20);
                                    }
                                }
                            }
                            current_kind = dungeon_actor_ring_anchor->action_id;
                            if ((current_kind != 0x19) && (current_kind != 0x1B)
                                && ((prev_script_motion_phase == 0x1B)
                                    || (prev_script_motion_phase == 0x1F)
                                    || (prev_script_motion_phase == 0x20)
                                    || (script_motion_phase == 0x1B)
                                    || (script_motion_phase == 0x1F)
                                    || (script_motion_phase == 0x20))) {
                                queue_pool_service_script(&kewne_script_flag_bit_5_pool_script);
                                entity->pending_turn_updates = 0U;
                                actor_in->action_phase = 0;
                                actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                actor_in->tail.scratch.kewne_uncached.event_flags = (actor_in->tail.scratch.kewne_uncached.event_flags | 0x20);
                            }
                        }
                        if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                            if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x4000)) {
                                event_2 = &reference_tile_object;
                                if ((SPRITE_TILE_PAIR(event_2) == 0x2B2D)
                                    || (SPRITE_TILE_PAIR(event_2) == 0x2C2D)) {
                                    event_x_2 = event_2->tile_x;
                                    if (((event_x_2 <<= 6) + 0x20) == view_reference_entity.x.w.i) {
                                        if (((event_2->tile_y << 6) + 0x20)
                                            == view_reference_entity.y.w.i) {
                                            queue_pool_service_script(&kewne_script_flag_bit_14_pool_script);
                                            entity->pending_turn_updates = 0U;
                                            actor_in->action_phase = 0;
                                            actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                            actor_in->tail.scratch.kewne_uncached.event_flags =
                                                (actor_in->tail.scratch.kewne_uncached.event_flags | 0x4000);
                                        }
                                    }
                                }
                                if (dungeon_actor_ring_anchor->action_id == 0x1C) {
                                    queue_pool_service_script(&kewne_script_flag_bit_14_pool_script);
                                    entity->pending_turn_updates = 0U;
                                    actor_in->action_phase = 0;
                                    actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                    actor_in->tail.scratch.kewne_uncached.event_flags =
                                        (actor_in->tail.scratch.kewne_uncached.event_flags | 0x4000);
                                }
                            }
                            if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x200)
                                    && (event_3 = &reference_tile_object,
                                        ((u32) (SPRITE_TILE_PAIR(event_3) - 0xB36) < 2U))
                                    && (position_3 = &view_reference_entity,
                                        event_x_3 = event_3->tile_x,
                                        (((event_x_3 <<= 6) + 0x20) == position_3->x.w.i))
                                    && (((event_3->tile_y << 6) + 0x20)
                                        == position_3->y.w.i)) {
                                    queue_pool_service_script(&kewne_script_flag_bit_9_pool_script);
                                    entity->pending_turn_updates = 0U;
                                    actor_in->action_phase = 0;
                                    actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                    actor_in->tail.scratch.kewne_uncached.event_flags =
                                        (actor_in->tail.scratch.kewne_uncached.event_flags | 0x200);
                                }
                                if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                    if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x8000)
                                        && (event_4 = &reference_tile_object,
                                            ((u32) (SPRITE_TILE_PAIR(event_4) - 0x1236) < 2U))
                                        && (position_4 = &view_reference_entity,
                                            event_x_4 = event_4->tile_x,
                                            (((event_x_4 <<= 6) + 0x20) == position_4->x.w.i))
                                        && (((event_4->tile_y << 6) + 0x20)
                                            == position_4->y.w.i)) {
                                        queue_pool_service_script(&kewne_script_flag_bit_15_pool_script);
                                        entity->pending_turn_updates = 0U;
                                        actor_in->action_phase = 0;
                                        actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                        actor_in->tail.scratch.kewne_uncached.event_flags =
                                            (actor_in->tail.scratch.kewne_uncached.event_flags | 0x8000);
                                    }
                                    if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                        if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 2)) {
                                            event_5 = &reference_tile_object;
                                            if ((u32) (SPRITE_TILE_PAIR(event_5) - 0x1D07) < 2U) {
                                                event_x_5 = event_5->tile_x;
                                                if (((event_x_5 <<= 6) + 0x20) == view_reference_entity.x.w.i) {
                                                    if (((event_5->tile_y << 6) + 0x20)
                                                        == view_reference_entity.y.w.i) {
                                                        queue_pool_service_script(&kewne_spawn_pool_script);
                                                        entity->pending_turn_updates = 0U;
                                                        actor_in->action_phase = 0;
                                                        actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                        actor_in->tail.scratch.kewne_uncached.event_flags =
                                                            (actor_in->tail.scratch.kewne_uncached.event_flags | 2);
                                                    }
                                                }
                                            }
                                            if ((dungeon_actor_ring_anchor->action_id
                                                 != 0x19) && ((flag_base->pressed_buttons) & PAD_CIRCLE)) {
                                                queue_pool_service_script(&kewne_spawn_pool_script);
                                                entity->pending_turn_updates = 0U;
                                                actor_in->action_phase = 0;
                                                actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                actor_in->tail.scratch.kewne_uncached.event_flags =
                                                    (actor_in->tail.scratch.kewne_uncached.event_flags | 2);
                                            }
                                        }
                                        if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                            if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 4)) {
                                                event_6 = &reference_tile_object;
                                                if ((u32) (SPRITE_TILE_PAIR(event_6) - 0x291E) < 3U) {
                                                    event_x_6 = event_6->tile_x;
                                                    if (((event_x_6 <<= 6) + 0x20) == view_reference_entity.x.w.i) {
                                                        if (((event_6->tile_y << 6) + 0x20)
                                                            == view_reference_entity.y.w.i) {
                                                            queue_pool_service_script(&kewne_script_flag_bit_2_pool_script);
                                                            entity->pending_turn_updates = 0U;
                                                            actor_in->action_phase = 0;
                                                            actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                            actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                (actor_in->tail.scratch.kewne_uncached.event_flags | 4);
                                                        }
                                                    }
                                                }
                                                if ((dungeon_actor_ring_anchor->action_id
                                                     != 0x19) && (flag_base->buttons & PAD_TRIANGLE)) {
                                                    queue_pool_service_script(&kewne_script_flag_bit_2_pool_script);
                                                    entity->pending_turn_updates = 0U;
                                                    actor_in->action_phase = 0;
                                                    actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                    actor_in->tail.scratch.kewne_uncached.event_flags =
                                                        (actor_in->tail.scratch.kewne_uncached.event_flags | 4);
                                                }
                                            }
                                            if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x10)
                                                    && (dungeon_actor_ring_anchor->action_id
                                                        != 0x23)) {
                                                    scan_index_10 = 0;
                                                    scan_kind = 0xF;
                                                    scan_group = 2;
                                                    scan_10 = GAME_STATE;
                                                    do {
                                                        if ((scan_10->items[scan_index_10].kind == scan_kind) && (scan_10->items[scan_index_10].subtype == scan_group)) {
                                                            queue_pool_service_script(&kewne_script_flag_bit_4_pool_script);
                                                            entity->pending_turn_updates = 0U;
                                                            actor_in->action_phase = 0;
                                                            actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                            actor_in->tail.scratch.kewne_uncached.event_flags |= 0x10;
                                                            break;
                                                        }
                                                        scan_index_10 += 1;
                                                    } while (scan_index_10 < 0x14);
                                                }
                                                if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                    if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x80)
                                                        && (dungeon_actor_ring_anchor->action_id
                                                            != 0x23)) {
                                                        scan_index_80 = 0;
                                                        scan_kind = 0x12;
                                                        scan_group = 0x15;
                                                        scan_80 = GAME_STATE;
                                                        do {
                                                            if ((scan_80->items[scan_index_80].kind == scan_kind) && (scan_80->items[scan_index_80].subtype == scan_group)) {
                                                                queue_pool_service_script(&kewne_script_flag_bit_7_pool_script);
                                                                entity->pending_turn_updates = 0U;
                                                                actor_in->action_phase = 0;
                                                                actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                                actor_in->tail.scratch.kewne_uncached.event_flags |= 0x80;
                                                                break;
                                                            }
                                                            scan_index_80 += 1;
                                                        } while (scan_index_80 < 0x14);
                                                    }
                                                    if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                        if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x100)
                                                            && (dungeon_actor_ring_anchor->action_id
                                                                != 0x23)) {
                                                            scan_index_100 = 0;
                                                            scan_kind = 4;
                                                            scan_group = 1;
                                                            scan_100 = GAME_STATE;
                                                            do {
                                                                if ((scan_100->items[scan_index_100].kind == scan_kind) && ((scan_type = scan_100->items[scan_index_100].subtype) == scan_group)) {
                                                                    queue_pool_service_script(&kewne_script_flag_bit_8_pool_script);
                                                                    entity->pending_turn_updates = 0U;
                                                                    actor_in->action_phase = 0;
                                                                    actor_in->tail.scratch.kewne_uncached.event_state = scan_type;
                                                                    actor_in->tail.scratch.kewne_uncached.event_flags |= 0x100;
                                                                    break;
                                                                }
                                                                scan_index_100 += 1;
                                                            } while (scan_index_100 < 0x14);
                                                        }
                                                        if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                            if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x40)
                                                                && (event_7 = &reference_tile_object,
                                                                    ((u32) (SPRITE_TILE_PAIR(event_7)
                                                                - 0x161C) < 7U))
                                                                && (position_7 = &view_reference_entity,
                                                                    event_x_7 =
                                                                    event_7->tile_x,
                                                                    (((event_x_7 <<= 6) + 0x20)
                                                                == position_7->x.w.i))
                                                                && (((event_7->tile_y << 6)
                                                                + 0x20) == position_7->y.w.i)) {
                                                                queue_pool_service_script(&kewne_script_flag_bit_6_pool_script);
                                                                entity->pending_turn_updates = 0U;
                                                                actor_in->action_phase = 0;
                                                                actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                                actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                    (actor_in->tail.scratch.kewne_uncached.event_flags | 0x40);
                                                            }
                                                            if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                                if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x400)
                                                                    && (event_8 = &reference_tile_object,
                                                                        ((u32) (SPRITE_TILE_PAIR(event_8)
                                                                    - 0x2036) < 2U))
                                                                    && (position_8 = &view_reference_entity,
                                                                        event_x_8 =
                                                                        event_8->tile_x,
                                                                        (((event_x_8 <<= 6) + 0x20)
                                                                    == position_8->x.w.i))
                                                                    && (((event_8->tile_y
                                                                    << 6) + 0x20)
                                                                        == position_8->y.w.i)) {
                                                                    queue_pool_service_script(&kewne_script_flag_bit_10_pool_script);
                                                                    entity->pending_turn_updates = 0U;
                                                                    actor_in->action_phase = 0;
                                                                    actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                                    actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                        (actor_in->tail.scratch.kewne_uncached.event_flags
                                                                        | 0x400);
                                                                }
                                                                if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                                    if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x800)
                                                                        && ((reference_tile_position_alias == 0x31E)
                                                                            || (reference_tile_position_alias == 0x41E)
                                                                            || (reference_tile_position_alias == 0x51E)
                                                                            || (reference_tile_position_alias == 0x61E)
                                                                            || (reference_tile_position_alias == 0x71E)
                                                                            || (reference_tile_position_alias == 0x81E))
                                                                        && (event_9 = &reference_tile_object,
                                                                            position_9 = &view_reference_entity,
                                                                            (((event_9->tile_x << 6)
                                                                        + 0x20) == position_9->x.w.i))
                                                                        && (((event_9->tile_y << 6)
                                                                        + 0x20) == position_9->y.w.i)) {
                                                                        queue_pool_service_script(&kewne_script_flag_bit_11_pool_script);
                                                                        entity->pending_turn_updates = 0U;
                                                                        actor_in->action_phase = 0;
                                                                        actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                                        actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                            (actor_in->tail.scratch.kewne_uncached.event_flags
                                                                            | 0x800);
                                                                    }
                                                                    if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                                        if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x1000)) {
                                                                            if (((u32) (reference_tile_position_alias
                                                                                - 0x2C1E) < 3U)
                                                                                || (reference_tile_position_alias
                                                                                    == 0x2D1E)
                                                                                || (reference_tile_position_alias
                                                                                    == 0x2D1F)
                                                                                || (reference_tile_position_alias
                                                                                    == 0x2D20)) {
                                                                                event_10 = &reference_tile_object;
                                                                                if ((((event_10->tile_x
                                                                                       << 6) + 0x20)
                                                                                           == view_reference_entity.x.w.i)
                                                                                    && (((event_10->tile_y
                                                                                    << 6) + 0x20)
                                                                                        == view_reference_entity.y.w.i)) {
                                                                                    queue_pool_service_script(&kewne_script_flag_bit_12_pool_script);
                                                                                    entity->pending_turn_updates =
                                                                                        0U;
                                                                                    actor_in->action_phase =
                                                                                        0;
                                                                                    actor_in->tail.scratch.kewne_uncached.event_state =
                                                                                        1U;
                                                                                    actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                                        (actor_in->tail.scratch.kewne_uncached.event_flags
                                                                                        | 0x1000);
                                                                                }
                                                                            }
                                                                        }
                                                                        if (actor_in->tail.scratch.kewne_uncached.event_state == 0) {
                                                                            if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x2000)
                                                                                && (event_11 = &reference_tile_object,
                                                                                    ((u32) (SPRITE_TILE_PAIR(event_11)
                                                                                - 0x121C) < 7U))
                                                                                && (position_11 = &view_reference_entity,
                                                                                    event_x_9 =
                                                                                    event_11->tile_x,
                                                                                    (((event_x_9 <<= 6) + 0x20)
                                                                                == position_11->x.w.i))
                                                                                && (((event_11->tile_y
                                                                                << 6) + 0x20)
                                                                                    == position_11->y.w.i)) {
                                                                                queue_pool_service_script(&kewne_script_flag_bit_13_pool_script);
                                                                                entity->pending_turn_updates = 0U;
                                                                                actor_in->action_phase = 0;
                                                                                actor_in->tail.scratch.kewne_uncached.event_state = 1U;
                                                                                actor_in->tail.scratch.kewne_uncached.event_flags =
                                                                                    (actor_in->tail.scratch.kewne_uncached.event_flags
                                                                                    | 0x2000);
                                                                            }
                                                                            if (actor_in->tail.scratch.kewne_uncached.event_state
                                                                                == 0) {
                                                                                if (!(actor_in->tail.scratch.kewne_uncached.event_flags & 0x10000)) {
                                                                                    if (scripted_status_target == NULL) {
                                                                                        scripted_status_target = find_pulunpa_in_ring(entity);
                                                                                    }
                                                                                    if (scripted_status_target != NULL) {
                                                                                        nearby_tile = scripted_status_target->sprite;
                                                                                        nearby_event = &reference_tile_object;
                                                                                        event_x = nearby_event->tile_x;
                                                                                        distance_x =
                                                                                            event_x - nearby_tile->tile_x;
                                                                                        distance_x = abs(distance_x);
                                                                                        if (distance_x < 4) {
                                                                                            event_y =
                                                                                                nearby_event->tile_y;
                                                                                            distance_y =
                                                                                                event_y - nearby_tile->tile_y;
                                                                                            distance_y =
                                                                                                abs(distance_y);
                                                                                            if (distance_y < 4) {
                                                                                                scaled_x = event_x << 6;
                                                                                                if (((scaled_x + 0x20)
                                                                                                     == view_reference_entity.x.w.i)
                                                                                                    && (((event_y << 6)
                                                                                                    + 0x20) == view_reference_entity.y.w.i)) {
                                                                                                    queue_pool_service_script(&kewne_uncached_near_pulunpa_script);
                                                                                                    entity->pending_turn_updates =
                                                                                                        0U;
                                                                                                    actor_in->action_phase =
                                                                                                        0;
                                                                                                    actor_in->tail.scratch.kewne_uncached.event_state =
                                                                                                        1U;
                                                                                                    actor_in->tail.scratch.kewne_uncached.event_flags |= 0x10000;
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (actor_in->tail.scratch.kewne_uncached.event_state != 0) {
        dungeon_floor_flags |= 0x200000;
    } else {
        clear_flags = dungeon_floor_flags;
        clear_flags &= 0xFFDFFFFF;
        dungeon_floor_flags = clear_flags;
    }
    if (g_dungeon_status.flags & 0x2000) {
        update_special = actor_in->unk_8C.handler;
        if (update_special == dispatch_kewne_uncached_actions) {
            update_special(actor_in, motion_in, sprite, entity);
            return;
        }
        entity->movement_queue_state &= 0x7F;
        return;
    }
    previous_state = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor_in, motion_in, sprite, entity) == 0) {
        update_actor = actor_in->unk_8C.handler;
        if (update_actor != NULL) {
            update_actor(actor_in, motion_in, sprite, entity);
        }
        kewne_uncached_callbacks[actor_in->action_id](actor_in, motion_in, sprite, entity);
        if ((s16) previous_state != entity->pending_turn_updates) {
            try_move_actor_to_valid_position(actor_in, motion_in, sprite, entity);
        }
        motion_x = motion_in->x.v;
        velocity_x = motion_in->velocity_x.v;
        motion_y = motion_in->y.v;
        velocity_y = motion_in->velocity_y.v;
        motion_in->x.v = motion_x + velocity_x;
        motion_in->y.v = motion_y + velocity_y;
        if (!(entity->flags1C & 0x40000) && !(actor_in->action_state_flags & 8)) {
            motion_in->velocity_z.v = (motion_in->velocity_z.v
                + ((actor_in->fall_ticks) * 0x14000));
            actor_in->fall_ticks += 1;
        } else {
            actor_in->fall_ticks = 0;
        }
        actor_in->height_offset.value = (s32) (actor_in->height_offset.value
            + motion_in->velocity_z.v);
        facing = VIEW_DIRECTION(entity->facing);
        sprite_facing = facing;
        if (actor_in->sprite_direction != sprite_facing) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite, facing_frames[sprite_facing],
                sprite->frame_index);
            actor_in->sprite_direction = facing;
        }
        if (dir_sprite_flag[sprite_facing] != 0) {
            tail_value = sprite->flags;
            tail_value |= SPRITE_FLIP_X;
            sprite->flags = tail_value;
        } else {
            first_flags = sprite->flags;
            sprite->flags = first_flags & ~SPRITE_FLIP_X;
        }
        sprite_flags = sprite->flags;
        fixed_flags = sprite_flags & SPRITE_OFFSCREEN;
        if (fixed_flags == 0) {
            apply_monster_koyaw_data(entity->flags1C, &sprite->color);
            if (!(entity->flags1C & ACTOR_PARALYZED)) {
                if (!(sprite->flags & 0x40)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags = (u16) (sprite->flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
                entity->flags1C = (entity->flags1C & 0xFFFBFFFF);
            }
            moving_flags = entity->flags1C & ACTOR_GROUNDED_CLEAR_MASK;
            entity->flags1C = moving_flags;
            if (moving_flags & 0x40000) {
                if (!(sprite->flags & 0x40)
                    && (sprite->frameTable == &kewne_uncached_frame_set_1)) {
                    if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
                        actor_in->unk_9E = 0U;
                        actor_in->unk_A0.value = 0;
                    }
                    if ((u32) ((u8) sprite->frame_index - 1) < 4U) {
                        bob_phase = actor_in->unk_9E;
                        actor_in->unk_9E = bob_phase + 1;
                        actor_in->unk_A0.value =
                            (s32) (actor_in->unk_A0.value
                            + (rsin((s16) bob_phase * 0xAA) << 5));
                    } else {
                        bob_phase_wide = actor_in->unk_9E;
                        actor_in->unk_9E = bob_phase_wide + 1;
                        actor_in->unk_A0.value =
                            (s32) (actor_in->unk_A0.value
                            + (rsin((s16) bob_phase_wide * 0xAA) << 6));
                    }
                }
                if (!(actor_in->action_state_flags & 8)) {
                    tail_acc = (u16)actor_in->height_offset.parts.high;
                    height = actor_in->height_offset.parts.high;
                    if (height >= -0x1F) {
                        final_tail_value = tail_acc - 8;
                        actor_in->height_offset.parts.high = final_tail_value;
                    } else if (height < -0x28) {
                        final_tail_value = tail_acc + 8;
                        actor_in->height_offset.parts.high = final_tail_value;
                    }
                }
            } else {
                s32 landing_delta;
                s32 landing_offset;

                landing_offset = actor_in->unk_A0.value;
                actor_in->unk_9E = 0U;
                actor_in->unk_A0.value = 0;
                actor_in->height_offset.value = (s32) (actor_in->height_offset.value
                    - landing_offset);
                if (!(actor_in->action_state_flags & 8)) {
                    landing_delta = sample_terrain_surface_height(((u16) motion_in->x.w.i),
                        ((u16) motion_in->y.w.i), entity->ground_height - 0x20)
                        - (u16)entity->ground_height;
                    if ((s16) landing_delta < actor_in->height_offset.parts.high) {
                        actor_in->height_offset.parts.high = landing_delta;
                        actor_in->fall_ticks = 0;
                        motion_in->velocity_z.v = 0;
                        entity->flags1C |= ACTOR_GROUNDED;
                    }
                }
            
            }
        } else {
            fixed_flags = sprite_flags & SPRITE_ANIM_PAUSED;
            if (fixed_flags != 0) {
                fixed_flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
                sprite->flags = (u16) fixed_flags;
            } else {
                fixed_flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
                sprite->flags = (u16) fixed_flags;
            }
            fixed_entity_flags = entity->flags1C & ACTOR_GROUNDED_CLEAR_MASK;
            entity->flags1C = fixed_entity_flags;
            if (!(fixed_entity_flags & 0x40000)) {
                bob_offset = actor_in->unk_A0.value;
                actor_in->unk_9E = 0U;
                actor_in->unk_A0.value = 0;
                actor_in->height_offset.value = (s32) (actor_in->height_offset.value
                    - bob_offset);
                if (!(actor_in->action_state_flags & 8)) {
                    ground_delta = sample_terrain_surface_height(((u16) motion_in->x.w.i),
                        ((u16) motion_in->y.w.i), entity->ground_height - 0x20)
                        - (u16)entity->ground_height;
                    if ((s16) ground_delta < actor_in->height_offset.parts.high) {
                        actor_in->height_offset.parts.high = ground_delta;
                        actor_in->fall_ticks = 0;
                        motion_in->velocity_z.v = 0;
                        entity->flags1C |= ACTOR_GROUNDED;
                    }
                }
            } else {
                if (!(sprite->flags & 0x40)
                    && (sprite->frameTable == &kewne_uncached_frame_set_1)) {
                    if (SPRITE_FRAME_PAIR(sprite) == 0x100) {
                        actor_in->unk_9E = 0U;
                        actor_in->unk_A0.value = 0;
                    }
                    if ((u32) ((u8) sprite->frame_index - 1) < 4U) {
                        fixed_bob_phase = actor_in->unk_9E;
                        actor_in->unk_9E = fixed_bob_phase + 1;
                        actor_in->unk_A0.value =
                            (s32) (actor_in->unk_A0.value
                            + (rsin((s16) fixed_bob_phase * 0xAA) << 5));
                    } else {
                        fixed_bob_phase_wide = actor_in->unk_9E;
                        actor_in->unk_9E = fixed_bob_phase_wide + 1;
                        actor_in->unk_A0.value =
                            (s32) (actor_in->unk_A0.value
                            + (rsin((s16) fixed_bob_phase_wide * 0xAA) << 6));
                    }
                }
                if (!(actor_in->action_state_flags & 8)) {
                    tail_acc = (u16)actor_in->height_offset.parts.high;
                    height = actor_in->height_offset.parts.high;
                    if (height >= -0x1F) {
                        final_tail_value = tail_acc - 8;
                        actor_in->height_offset.parts.high = final_tail_value;
                    } else if (height < -0x28) {
                        final_tail_value = tail_acc + 8;
                        actor_in->height_offset.parts.high = final_tail_value;
                    }
                }
            }
        }
        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_REFRESH_GROUND) {
            entity->flags1C = (entity_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK);
            ground_height = sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
                (sprite->tile_y << 6) | 0x20, entity->ground_height - 0x20);
            if (ground_height < 0x200) {
                actor_in->height_offset.parts.high = actor_in->height_offset.parts.high
                    + (entity->ground_height - ground_height);
                entity->ground_height = ground_height;
            }
        }
        motion_in->z.w.i = (s16) ((entity->ground_height
            + actor_in->height_offset.parts.high) - actor_in->unk_A0.parts.high);
        sprite->flags = (u16) (sprite->flags | 0x40);
    }
    return;
}
