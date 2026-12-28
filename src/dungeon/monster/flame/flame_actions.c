#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "engine/graphics/image_commands.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Flame actor spawning, child displays, action updates, and textured effects. */
#include "dungeon/monster/flame.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/sprite.h"
#include "engine/cd.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/level/tile.h"
#include "shared/disc_layout.h"
#include "dungeon/level/terrain_surface_height_api.h"

ActorRecord *(*const resource06_slot0_entry0)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id) = spawn_flame;
void (*const resource06_slot0_entry1)(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *entity) = update_flame_motion_and_facing;

/* Creates a Flame actor with three child display objects and initializes its status and tile placement. */
ActorRecord *spawn_flame(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    ActorRecord *slot_base;
    SpriteFrameState *part_b;
    ActorRecord *work;
    s32 setup_value;
    s32 work_flags;
    s32 child_index;
    s32 entry_index;

    work = 0;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_flame_motion_and_facing;
        work->creature.species = MONSTER_FLAME;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        slot_base = work;
        kind = kind_flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->frameTable = flame_direction_frames;
        part_b->tile_x = tile_x;
        part_b->tile_y = tile_y;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            setup_value = work->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work_flags = work->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.property_flags = setup_value;
            work->creature.state_flags = work_flags;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            setup_value = work->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            work_flags = work->creature.state_flags | ACTOR_PLAYER_SIDE;
            work->creature.property_flags = setup_value;
            work->creature.state_flags = work_flags;
        } else {
            if ((kind_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    setup_value = generate_random_value();
                    if (setup_value & 1) {
                        work->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      NEW_MONSTER_SLEEP_TIME());
                        part_b->frameTable = flame_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, kind_flags);

        slot_base->action_id = ACTOR_STATE_NONE;
        slot_base->route_room = -1;
        slot_base->action_callback.handler = dispatch_flame_actions;
        work->creature.state_flags |= ACTOR_HOVERING;
        slot_base->height_offset.parts.high = -24;
        slot_base->action_count = 3;
        for (child_index = 0; child_index < slot_base->action_count; child_index++) {
            ObjectNodeHeader *child_obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);

            slot_base->action_data.nodes[child_index] = child_obj;
            if (child_obj != 0) {
                BlockSpriteBody *child_work = NODE_BODY(child_obj);

                if (child_index != 0) {
                    child_work->entry_count = 1;
                } else {
                    child_work->entry_count = 2;
                }
                for (entry_index = 0; entry_index < child_work->entry_count; entry_index++) {
                    SpriteFrameState *entry = &child_work->entries[entry_index];
                    struct SpriteBundle **bundle = part_b->animation_resource;

                    entry->color.word = 0x00C0C0C0;
                    entry->animation_resource = bundle;
                    slot_base->action_data.nodes[child_index]->update_callback = advance_block_sprite_entries;
                    entry->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    select_sprite_entry(entry, (s16)(child_index + 0x19), 0);

                    entry->tpage_abr = BLEND_ADD_QUARTER;
                    entry->clut = part_b->clut - CLUT_ROWS(2);
                    child_work->source_id = child_index + 1;
                    set_animation_part_draw_callback_by_id(part_b, draw_sprite_effect_quads, child_work->source_id);
                    child_work->owner_flags = &obj->flags;
                }
            }
        }
        slot_base->action_state_flags |= FLAME_CLIPS_REPEAT;
        try_move_actor_to_valid_position(slot_base, part_a, part_b, work);
    }
    return work;
}

/* Runs actor callbacks and updates child sprite colors, facing, animation, motion, and ground contact. */
void update_flame_motion_and_facing(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *subject = actor;   /* the second copy of the body pointer is load-bearing: it changes the callee-save order */
    s16 state_index;
    s32 sprite_index;
    u32 global_flags;
    DungeonGlobalStatus *status = &g_dungeon_status;
    ObjectNodeHeader *part_base;
    ActorActionHandler callback;
    u16 entity_flags;
    s32 subject_flags;
    s16 ground_height;
    s32 bob_offset;
    s16 floor_offset;
    s32 height_limit;
    u16 height_raw;
    u16 height_raw2;
    s32 height_offset;
    s32 ground_offset;
    BlockSpriteBody *model_state;
    SpriteFrameState *sprite_data;
    s32 view_dir;
    u32 new_height;

    part_base = actor->action_data.nodes[0];
    global_flags = status->flags;
    model_state = NODE_BODY(part_base);

    sprite_data = model_state->entries;
    if (global_flags & TURN_ACTORS_CHOOSE) {
        callback = actor->action_callback.handler;
        if (callback == dispatch_flame_actions) {
            callback(actor, motion, sprite, actor);
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
    } else {

        state_index = actor->creature.pending_turn_updates;
        if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) == 0) {
            ActorActionHandler actor_callback;

            actor_callback = actor->action_callback.handler;
            if (actor_callback != 0) {
                actor_callback(actor, motion, sprite, actor);
            }
            flame_callbacks[actor->action_id](actor, motion, sprite, actor);

            if (state_index != actor->creature.pending_turn_updates) {
                try_move_actor_to_valid_position(actor, motion, sprite, actor);
            }

            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;

            if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
                !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
                actor->fall_ticks++;
            } else {
                actor->fall_ticks = 0;
            }
            actor->height_offset.value += motion->velocity_z.v;

            if (subject->creature.state_flags & ACTOR_ASLEEP) {
                if (actor->action_state_flags & FLAME_SLEEP_FORM) {
                    sprite_data[0].color.word = sprite_data[1].color.word = COLOR_NEUTRAL;
                } else if (sprite_data[0].color.c.r >= 8) {
                    sprite_data[1].color.word += 0xFFF7F7F8;
                    sprite_data[0].color.word = sprite_data[1].color.word;
                }

                if (sprite_data[0].flags & SPRITE_ANIM_DONE) {
                    if (sprite_data[0].color.c.r < 8 ||
                        (actor->action_state_flags & FLAME_SLEEP_FORM)) {
                        u16 actor_flags = actor->action_state_flags;

                        if (!(actor_flags & FLAME_SLEEP_HIDDEN)) {
                            actor->action_state_flags = actor_flags | FLAME_SLEEP_FORM | FLAME_SLEEP_HIDDEN;
                            model_state->flags |= BLOCK_SPRITES_HIDDEN;
                            actor->action_work.parts.ticks =
                                (rand() & 7) + 0x10;
                        }
                    }
                }

                sprite_index = 0;
                if (--actor->action_work.parts.ticks == 0) {
                    actor->action_state_flags &= ~FLAME_SLEEP_HIDDEN;
                    model_state->flags &= ~BLOCK_SPRITES_HIDDEN;
                    if (model_state->entry_count > 0) {
                        do {
                            select_sprite_entry(&sprite_data[sprite_index], 0x1C, 0);
                            sprite_index++;
                        } while (sprite_index < model_state->entry_count);
                    }
                }
            } else {
                if (sprite_data[0].color.c.r >= COLOR_NEUTRAL_LEVEL) {
                    sprite_data[0].color.word = sprite_data[1].color.word = COLOR_NEUTRAL;
                } else {
                    sprite_data[1].color.word += 0x00080808;
                    sprite_data[0].color.word = sprite_data[1].color.word;
                }

                if (actor->action_state_flags & FLAME_SLEEP_FORM) {
                    actor->action_state_flags &= ~(FLAME_SLEEP_FORM | FLAME_SLEEP_HIDDEN);
                    model_state->flags &= ~BLOCK_SPRITES_HIDDEN;
                }

                if (actor->action_state_flags & FLAME_CAST_CLIP_DUE) {
                    select_sprite_entry(sprite_data, 0x1D, 0);
                    select_sprite_entry(&sprite_data[1], 0x1D, 0);
                    actor->action_state_flags &= ~FLAME_CAST_CLIP_DUE;
                } else if ((actor->action_state_flags & FLAME_CLIPS_REPEAT) &&
                           (sprite_data[0].flags & SPRITE_ANIM_DONE)) {

                    if (actor->action_id == ACTOR_STATE_RECOIL) {
                        select_sprite_entry(sprite_data, 0x19, 0);
                        select_sprite_entry(&sprite_data[1], 0x24, 0);
                    } else {
                        s32 random_value;

                        select_sprite_entry(sprite_data, 0x19, 0);
                        random_value = rand();
                        ground_offset = 0x24;
                        if (random_value & 3) {
                            ground_offset = 0x19;
                        }
                        select_sprite_entry(&sprite_data[1], ground_offset, 0);
                    }
                }
            }

            entity_flags = sprite->flags;
            if (!(entity_flags & SPRITE_OFFSCREEN)) {
                state_index = VIEW_DIRECTION(subject->creature.facing);

                if (actor->sprite_direction != (view_dir = state_index)) {
                    u8 *facing_frames = sprite->frameTable;
                    set_sprite_group_frame(sprite,
                                  facing_frames[view_dir],
                                  sprite->frame_index);
                    actor->sprite_direction = state_index;
                }

                if (dir_sprite_flag[view_dir] != 0) {
                    sprite->flags |= SPRITE_FLIP_X;
                } else {
                    sprite->flags &= ~SPRITE_FLIP_X;
                }

                if (actor->action_id != ACTOR_STATE_DEFEAT) {
                    apply_actor_status_tint(subject->creature.state_flags, &sprite->color);
                }

                if (!(subject->creature.state_flags & ACTOR_PARALYZED)) {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                        advance_sprite_animation_and_textures(sprite);
                    }
                } else {
                    sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                    subject->creature.state_flags &= ~ACTOR_HOVERING;
                }

                subject->creature.state_flags &= ~ACTOR_GROUNDED;
                subject_flags = subject->creature.state_flags;

                if (subject_flags & ACTOR_HOVERING) {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                        sprite->frameTable == flame_direction_frames) {
                        u16 bob_frame = actor->tail.scratch.flame.bob_frame++;
                        actor->tail.scratch.flame.bob_offset.value +=
                            rsin((s16)bob_frame * 0xAA) << 5;
                    }

                    if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                        ground_offset = (s16)(sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->creature.ground_height - HEIGHT_STEP) -
                                              subject->creature.ground_height);
                        height_offset = actor->height_offset.parts.high;
                        height_raw = actor->height_offset.parts.high;
                        height_limit = ground_offset - 0x18;
                        if (height_limit < height_offset) {

                            new_height = height_raw - HOVER_STEP;
                            actor->height_offset.parts.high = new_height;
                            subject_flags = subject->creature.state_flags;
                        } else {
                            height_limit = ground_offset;
                            height_limit -= 0x20;
                            height_limit = height_offset < height_limit;
                            if (height_limit) {
                                new_height = height_raw + HOVER_STEP;
                                actor->height_offset.parts.high = new_height;
                            }
                            subject_flags = subject->creature.state_flags;
                        }
                    } else {
                        subject_flags = subject->creature.state_flags;
                    }
                } else {
                    s32 reset_bob_offset;
                    s16 reset_ground_height;
                    s16 reset_floor_offset;

                    reset_bob_offset = actor->tail.scratch.flame.bob_offset.value;
                    actor->tail.scratch.flame.bob_frame = 0;
                    actor->tail.scratch.flame.bob_offset.value = 0;
                    actor->height_offset.value -= reset_bob_offset;
                    if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                        reset_ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->creature.ground_height - HEIGHT_STEP);
                        reset_floor_offset = reset_ground_height - subject->creature.ground_height;
                        if (reset_floor_offset < actor->height_offset.parts.high) {
                            actor->height_offset.parts.high = reset_floor_offset;
                            actor->fall_ticks = 0;
                            motion->velocity_z.v = 0;
                            subject->creature.state_flags |= ACTOR_GROUNDED;
                        }
                    }
                    subject_flags = subject->creature.state_flags;

                }
            } else {
                if (entity_flags & SPRITE_ANIM_PAUSED) {
                    sprite->flags = entity_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
                } else {
                    sprite->flags = entity_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
                }

                subject->creature.state_flags &= ~ACTOR_GROUNDED;
                subject_flags = subject->creature.state_flags;

                if (!(subject_flags & ACTOR_HOVERING)) {

                    bob_offset = actor->tail.scratch.flame.bob_offset.value;
                    actor->tail.scratch.flame.bob_frame = 0;
                    actor->tail.scratch.flame.bob_offset.value = 0;
                    actor->height_offset.value -= bob_offset;
                    if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                        ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->creature.ground_height - HEIGHT_STEP);
                        floor_offset = ground_height - subject->creature.ground_height;
                        if (floor_offset < actor->height_offset.parts.high) {
                            actor->height_offset.parts.high = floor_offset;
                            actor->fall_ticks = 0;
                            motion->velocity_z.v = 0;
                            subject->creature.state_flags |= ACTOR_GROUNDED;
                        }
                    }
                    subject_flags = subject->creature.state_flags;
                } else {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                        sprite->frameTable == flame_direction_frames) {
                        u16 bob_frame = actor->tail.scratch.flame.bob_frame++;
                        actor->tail.scratch.flame.bob_offset.value +=
                            rsin((s16)bob_frame * 0xAA) << 5;
                    }

                    if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                        ground_offset = (s16)(sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->creature.ground_height - HEIGHT_STEP) -
                                              subject->creature.ground_height);
                        height_offset = actor->height_offset.parts.high;
                        height_raw2 = actor->height_offset.parts.high;
                        height_limit = ground_offset - 0x18;
                        if (height_limit < height_offset) {
                            new_height = height_raw2 - HOVER_STEP;
                            actor->height_offset.parts.high = new_height;
                        } else {
                            height_limit = ground_offset;
                            height_limit -= 0x20;
                            height_limit = height_offset < height_limit;
                            if (height_limit) {
                                new_height = height_raw2 + HOVER_STEP;
                                actor->height_offset.parts.high = new_height;
                            }
                        }
                    }
                    subject_flags = subject->creature.state_flags;
                }
            }
            if (subject_flags & ACTOR_REFRESH_GROUND) {
                subject->creature.state_flags = subject_flags & ~ACTOR_REFRESH_GROUND;
                ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                    tile_center(sprite->tile_y),
                                       subject->creature.ground_height - HEIGHT_STEP);
                if (ground_height < TERRAIN_NO_FLOOR) {
                    actor->height_offset.parts.high +=
                        subject->creature.ground_height - ground_height;
                    subject->creature.ground_height = ground_height;
                }
            }

            motion->z.w.i = subject->creature.ground_height +
                                      actor->height_offset.parts.high -
                                      actor->tail.scratch.flame.bob_offset.halves.high;
            sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
        }
    }

}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_flame_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 distance;
    s8 room_id;
    u16 behavior_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_flame_path_step(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        u8 *animation_table;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == flame_sleep_direction_frames) {
            return;
        }
        animation_table = flame_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, animation_table, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == flame_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, flame_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        void *current_animation;
        u8 *animation_table;

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }

        current_animation = sprite->frameTable;
        animation_table = flame_direction_frames;
        if (current_animation != animation_table) {
            SELECT_VIEW_FRAMES(sprite, animation_table, actor->creature.facing);
            sprite->frame_ticks = 1;
            body->tail.scratch.flame.bob_offset.halves.high = 0;
            body->tail.scratch.flame.bob_frame = 0;
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, flame_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            s16 adjusted_offset;

            begin_carried_actor_state(body, position, sprite, actor);
            adjusted_offset = body->height_offset.parts.high - body->tail.scratch.flame.bob_offset.halves.high;
            body->tail.scratch.flame.bob_offset.halves.high = 0;
            body->tail.scratch.flame.bob_frame = 0;
            body->height_offset.parts.high = adjusted_offset;
            update_flame_parent_motion(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            if (apply_pending_actor_level_up(body, position, sprite, actor) != 0) {
                wait_to_begin_flame_replacement(body, position, sprite, actor);
            }
        }
    }

    room_id = ((s8)find_active_rect_containing_point(sprite->tile_x, sprite->tile_y));
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {

            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (move_actor_after_in_turn_order(actor,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_flame_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                behavior_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
                actor->creature.action_flags = behavior_flags;
                if (!(behavior_flags & ACTOR_ACTION_PENDING)) {
                    choose_flame_move(body, position, sprite, actor);
                    return;
                }
            }

            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ATTACK:
            case TURN_ACTION_SPECIAL:
                if (try_flame_attack(body, position, sprite, actor) != 0) {
                    return;
                }
                begin_monster_attack_without_gravity(body, position, sprite, actor);
                return;

            case TURN_ACTION_COMBINED_1:
            case TURN_ACTION_COMBINED_2:
            case TURN_ACTION_COMBINED_3:
            {
                ActorRecord *player;
                s16 facing_angle;

                facing_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &distance);
                player = primary_actor_record;
                actor->creature.facing = facing_angle;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, flame_spell_direction_frames, dispatch_flame_actions);
                    return;
                }
            }

            /* fallthrough */
            case TURN_ACTION_WAIT:
                update_actor_status_and_mp(actor);
                return;

            case TURN_ACTION_ABILITY_1:
            case TURN_ACTION_ABILITY_2:
            case TURN_ACTION_ABILITY_3:
                begin_actor_spell_action(body, position, sprite, flame_spell_direction_frames, dispatch_flame_actions);
                return;

            default:
                break;
            }
        }
        choose_flame_move(body, position, sprite, actor);
        return;
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}

/* Advances one stored path step, updates occupied tiles and facing, and sets the movement delay. */
void advance_flame_path_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 step_count;
    u8 *direction_table;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 tile_mask;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    direction_table = sprite->frameTable;
    if (direction_table != flame_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);

    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        old_x, old_y, sprite->tile_x, sprite->tile_y,
        &body->action_state_flags);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}

/* Chooses a clear step or attack, records the actor's path, and updates occupied tiles and movement
 * counts. */
void choose_flame_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor_data) {
    u16 dungeon_flags = g_dungeon_status.flags;
    s16 limit_detour = 0;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    s16 turn_index;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor_data->creature.movement_queue_state >= 0) {
        if (actor_data->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_flame_attack(body, position, sprite, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor_data, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
    actor_flags = actor_data->creature.state_flags;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor_data, sprite->tile_x, sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, blocker_sprite->tile_x, blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor_data->creature.facing = target_angle;
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor_data->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor_data->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor_data->creature.facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
                actor_data->creature.facing) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                u16 target_x;
                u16 target_y;
                target_x = reference_tile_object.tile_x +
                    dir_step_x[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];
                target_y = reference_tile_object.tile_y +
                    dir_step_y[(actor_data->creature.approach_direction + (primary_actor_record->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK];

                if (sprite->tile_x == target_x &&
                    sprite->tile_y == target_y) {
                    actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_x, target_y, &body->action_state_flags);
                actor_data->creature.facing = target_angle;
                if (check_directional_move_and_terrain(target_angle, sprite, actor_data,
                    HEIGHT_STEP) <= MOVE_BLOCKED) {
                    actor_data->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    limit_detour = 1;
                }
            } else {
                select_actor_route_target(sprite, body->route_room, actor_data,
                              &body->action_state_flags);
            }
        }
    } else if (sprite->room_index >= 0 &&
               dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
        select_actor_route_target(sprite, body->route_room, actor_data,
                      &body->action_state_flags);
    } else if (!(actor_data->creature.action_flags & ACTOR_ACTION_PENDING)) {
        blocker = probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
            actor_data->creature.facing);
        if (blocker != 0 &&
            (blocker->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                        actor_data->creature.ground_height - HEIGHT_STEP) != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor_data->creature.state_flags & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &reference_tile_object;
            actor_data->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (are_tiles_adjacent_no_cross_room_diagonal(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->creature.facing >> DIRECTION_SHIFT) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                                actor_data->creature.ground_height - HEIGHT_STEP) != 0) {
                        actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target(sprite, body->route_room, actor_data,
                          &body->action_state_flags);
        }
    }

    for (turn_index = 0; turn_index < DIRECTION_COUNT; turn_index++) {
        facing_or_flags = actor_data->creature.facing;
        if (body->action_state_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - actor_turn_angle_offsets[turn_index];
        } else {
            trial_angle = actor_data->creature.facing + actor_turn_angle_offsets[turn_index];
        }

        if (check_directional_move_and_terrain(trial_angle, sprite, actor_data, HEIGHT_STEP) > MOVE_BLOCKED) {
            short *x_step;

            if (turn_index >= 3 && limit_detour != 0) {
                actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }

            actor_data->creature.facing = trial_angle;
            actor_data->creature.path_x[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor_data->creature.path_y[actor_data->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor_data->creature.movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            x_step = dir_step_x;
            step_offset = FACING_DIRECTION(actor_data->creature.facing);
            x_step += step_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[step_offset];

            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                (actor_data->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_x != sprite->tile_x ||
                reference_tile_object.tile_y != sprite->tile_y)) {
            if (move_actor_after_in_turn_order(actor_data,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
    }

    if (turn_index >= DIRECTION_COUNT) {
        s32 progress = actor_data->creature.movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor_data->creature.movement_queue_state = progress;
        facing_or_flags = actor_data->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor_data->creature.action_flags = facing_or_flags;
        update_actor_status_and_mp(actor_data);
        return;
    }

    actor_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor_data->creature.pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor_data->creature.pending_turn_updates == 0) {
        actor_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x),
        tile_center(sprite->tile_y), actor_data->creature.ground_height - HEIGHT_STEP);
    if (turn_index < TERRAIN_NO_FLOOR) {
        actor_data->creature.ground_height = turn_index;
    }
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *neighbor;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->creature.movement_queue_state;
    actor_flags &= PATH_LENGTH_MASK;
    actor->creature.movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (status_flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return 0;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_monster_attack_without_gravity(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            SELECT_VIEW_FRAMES(sprite, flame_attack_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, 1, 0);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 resolve_flame_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = choose_creature_action_unless_blocked(position, secondary_context, entity, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_flame_move(entity, position, secondary_context, entity);
        result = 0;
        return result;
    }
    switch (state_type) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_flame_move(entity, position, secondary_context, entity);
        result = 0;
        return result;
    case TURN_CHOICE_ACT:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}

/*
 * When the actor reaches its tile, pays the step MP, advances status timers and, if the floor trap check is positive,
 * resumes flame actions. In TURN_FAST, sets hover height during the move and on resuming.
 */
void finish_flame_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_flame_actions;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_flame_actions only when it succeeds
 * and the signed floor-trap check returns positive.
 */
void finish_flame_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_flame_actions;
        }
    }
}

/* Times an attack animation and sound, applies damage, spends MP, and restores actor movement. */
void update_flame_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *direction_frames;

    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }
        direction_frames = flame_attack_direction_frames;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
        body->action_timer = 9;
        body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
        body->action_phase++;
        return;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = dispatch_flame_actions;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
        return;
    default:
        return;
    }
}

/* Starts a targeted spell, waits for loading and animation, then restores actor movement and status. */
void cast_flame_targeted_spell(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 phase;
    s16 is_special;
    s32 move_kind;
    ActorAbility *ability;
    ActorRecord *target;
    s8 target_x;
    s8 target_y;

    phase = body->action_phase;
    is_special = 0;
    switch (phase) {
    case ACTOR_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            move_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (move_kind) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        }
        if (ability->id != 0) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (is_special != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target =
                    scan_actor_along_heading(actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing, SPELL_CAST_SCAN_TILES);
                target_x = actor->creature.target_tile_x;
                target_y = actor->creature.target_tile_y;
                target_x = abs(target_x);
                target_y = abs(target_y);
                actor->creature.target_tile_x = target_x;
                actor->creature.target_tile_y = target_y;

            }

            body->action_state_flags |= FLAME_CAST_CLIP_DUE;
            if (create_actor_spell_effect(actor, ability, is_special,
                &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_timer = 0xE;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_flame_actions;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        body->action_timer--;
        if (body->action_timer > 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != flame_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_flame_actions;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}

/* Resolves Flame's targeted spell and clears its pending action after the spell completes. */

/* Applies a value change and knockback, decelerates the actor, then recenters it and restores movement. */
void update_flame_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 timer;
    s32 direction;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(entity->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(entity);
        motion->velocity_x.v =
            dir_step_x[direction] << 18;
        motion->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, flame_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (entity->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -=
            dir_step_x[direction] << 14;
        motion->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (entity->creature.hp == 0) {
            body->action_phase = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, flame_reset_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - current_x) << 15) >> 1;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 15) >> 1;
            motion->velocity_x.v += motion->velocity_x.v >> 1;
            motion->velocity_y.v += motion->velocity_y.v >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = dispatch_flame_actions;
        return;

    default:
        return;
    }
}

/* Fades the actor and its child sprites after defeat, awards experience, clears tile occupancy, and
 * unlinks it. */
void update_flame_defeat(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity)
{
    BlockSpriteBody *sprite_group = 0;
    s32 group_index;
    s32 sprite_index;

    switch (actor->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        actor->action_phase = ACTOR_DEFEAT_ANNOUNCE;
    /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity->creature.property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);

        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        actor->action_state_flags &= ~FLAME_CLIPS_REPEAT;
        for (group_index = 0; group_index < actor->action_count; group_index++) {
            sprite_group = NODE_BODY(actor->action_data.nodes[group_index]);
            for (sprite_index = 0; sprite_index < sprite_group->entry_count; sprite_index++) {
                SpriteFrameState *part = &sprite_group->entries[sprite_index];

                part->color.word = 0xFFFFFF;
                select_sprite_entry(part, 0x23, 0);
            }
        }
        actor->action_phase++;
        break;

    case ACTOR_DEFEAT_PLAY_OUT:
        for (group_index = 0; group_index < actor->action_count; group_index++) {
            sprite_group = NODE_BODY(actor->action_data.nodes[group_index]);
            for (sprite_index = 0; sprite_index < sprite_group->entry_count; sprite_index++) {
                sprite_group->entries[sprite_index].color.word -= 0x101010;
            }
        }
        if (sprite_group->entries[0].flags & SPRITE_ANIM_DONE) {
            SELECT_VIEW_FRAMES(sprite, flame_reset_direction_frames, entity->creature.facing);
            actor->action_timer = 0x80;
            actor->action_phase++;
        }
        break;

    case ACTOR_DEFEAT_FADE_OUT:
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = actor->action_timer;
        actor->action_timer -= 0x10;
        if (sprite->color.c.r != 0) {
            break;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (entity->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    }
}

/* Runs the shared hop and shrink update, then clears the high half of the stored bob offset of the Flame. */
void update_flame_hop_shrink(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, motion, sprite, actor);
    body->tail.scratch.flame.bob_offset.halves.high = 0;
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void advance_flame_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}

/* Runs update_actor_hop_and_grow and installs dispatch_flame_actions when it returns nonzero. */
void grow_hopping_flame(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}

/* Waits for a status effect to clear, updates actor status and activity counts, then restores movement. */
void update_sleeping_flame(ActorRecord *in_actor, ObjectPosition *position, SpriteFrameState *in_sprite, ActorRecord *in_entity) {
    void *context = position;
    s32 entity_flags;
    u16 stat_value;
    u16 stat_delta;
    u32 updated_flags;

    switch (in_actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(in_sprite, flame_sleep_direction_frames, in_entity->creature.facing);
        in_actor->action_timer = 0;

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        in_actor->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&in_entity->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(in_sprite, flame_sleep_direction_frames, in_entity->creature.facing);
            in_entity->creature.state_flags |= ACTOR_HOVERING;
            if (!(in_sprite->flags & SPRITE_OFFSCREEN)) {

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                in_actor->action_phase++;
                return;
            }
            in_entity->creature.state_flags &= ~ACTOR_ASLEEP;
            in_actor->action_callback.handler = dispatch_flame_actions;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (in_entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(in_actor, context, in_sprite, 0) != 0) {
                return;
            }
        }
        if (in_entity->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (has_pending_actor_or_turn_action(in_entity) != 0) {
            return;
        }
        entity_flags = in_entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {

            begin_carried_actor_state(in_actor, context, in_sprite, in_entity);
            stat_value = in_actor->height_offset.parts.high;
            stat_delta = in_actor->tail.scratch.flame.bob_offset.halves.high;
            in_actor->tail.scratch.flame.bob_offset.halves.high = 0;
            in_actor->tail.scratch.flame.bob_frame = 0;
            in_actor->height_offset.parts.high = stat_value - stat_delta;
            update_flame_parent_motion(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (in_entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(in_entity) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (move_actor_after_in_turn_order(in_entity,
                    NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(in_entity);
        on_actor_status_updated(in_entity);
        if (get_entity_effect_value(&in_entity->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 tile = in_sprite->room_index;

            if (((tile == origin->room_index) && (tile >= 0)) ||
                (get_tile_chebyshev_distance(origin, in_sprite) < 2)) {
                if (!(generate_random_value() & 7)) {
                    end_actor_status_effects(in_entity, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&in_entity->creature, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(in_sprite, flame_sleep_direction_frames, in_entity->creature.facing);

        updated_flags = in_entity->creature.state_flags;
        updated_flags |= ACTOR_HOVERING;
        in_entity->creature.state_flags = updated_flags;
        if (in_sprite->flags & SPRITE_OFFSCREEN) {
            in_entity->creature.state_flags &= ~ACTOR_ASLEEP;
            in_actor->action_callback.handler = dispatch_flame_actions;
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;

        in_actor->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;

        in_entity->creature.state_flags &= ~ACTOR_ASLEEP;

        in_actor->action_callback.handler = dispatch_flame_actions;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_for_flame_mp(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *anim, ActorRecord *actor) {
    DungeonGlobalStatus *scene_state_2;
    u32 actor_flags;

    switch (entity->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *scene_state;
        u8 *direction_anims;

        if (!(anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        scene_state = &g_dungeon_status;
        scene_state->activity_counts.parts.pending_action_count--;
        direction_anims = flame_sleep_direction_frames;
        SELECT_VIEW_FRAMES(anim, direction_anims, actor->creature.facing);
        entity->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *status_page;

            SELECT_VIEW_FRAMES(anim, flame_reset_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            status_page = &g_dungeon_status;
            status_page->activity_counts.parts.pending_action_count++;
            entity->action_phase++;
            return;
        }

        scene_state_2 = &g_dungeon_status;
        if (scene_state_2->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(entity, position, anim, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, anim, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            u16 entity_value;
            u16 pending_delta;

            begin_carried_actor_state(entity, position, anim, actor);
            entity_value = entity->height_offset.parts.high;
            pending_delta = entity->tail.scratch.flame.bob_offset.halves.high;
            entity->tail.scratch.flame.bob_offset.halves.high = 0;
            entity->tail.scratch.flame.bob_frame = 0;
            entity->height_offset.parts.high = entity_value - pending_delta;
            update_flame_parent_motion(entity, position, anim, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(anim, flame_reset_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        scene_state_2->activity_counts.parts.pending_action_count++;
        entity->action_phase++;
        return;
    case ACTOR_REST_END:
        if (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *scene_state;

            scene_state = &g_dungeon_status;
            scene_state->activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_ASLEEP | ACTOR_MP_EMPTY);
            entity->action_callback.handler = dispatch_flame_actions;
        }

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes flame actions if the floor trap check is positive.
 */
void update_flame_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, motion, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = dispatch_flame_actions;
    } else if (sprite->frameTable == flame_sleep_direction_frames && !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
    }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_flame_actions only when it succeeds
 * and the signed floor-trap check returns positive.
 */
void finish_flame_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_flame_actions;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_flame_actions when it returns
 * nonzero.
 */
void finish_flame_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}

/* Runs update_actor_random_warp and installs dispatch_flame_actions when it returns nonzero. */
void update_flame_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}

/* Runs update_actor_fade_in and installs dispatch_flame_actions when it returns nonzero. */
void finish_flame_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, motion, sprite)) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}

/* Projects visible sprites in the linked effect chain using the shared depth adjustment. */
s32 project_flame_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite)
{
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = flame_sprite_vertex_y_offset[0];

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Projects linked effects and queues brightness-scaled point and drawing-mode packets by depth. */
s32 append_linked_shaded_point_packets(PointRecord *point, ObjectPosition *position)
{
    GameWork *work = &g_game_work;
    GpuContext *context = work->draw_buffer;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *packet;
    DR_MODE *mode;
    ObjectNodeHeader *next_node;

    scratch->packet_cursor = context->packetCursor;
    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        packet = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = packet + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            packet->color.word = point->color;
            packet->color.c.r = packet->color.c.r * point->brightness / 256;
            packet->color.c.g = packet->color.c.g * point->brightness / 256;
            packet->color.c.b = packet->color.c.b * point->brightness / 256;
            setlen(packet, GPU_TILE_1_LENGTH);
            packet->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode = scratch->packet_cursor;
            scratch->packet_cursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);
            addPrim(&scratch->ordering_table[scratch->sort_depth], mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node == 0) {
            break;
        }
        point = NODE_BODY(next_node);
        position = next_node->position;
    }

    work->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Moves the effect with directional jitter and a vertical offset, reduces its speed, and removes it on
 * timeout. */
void advance_randomized_motion_and_complete(PointRecord *object_data, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 random_value;
    s32 lowered_z;

    position->x.v += ((dir_step_x[object_data->direction] * object_data->brightness) << 7) + (rand() & 0x7FFF);
    position->y.v += ((dir_step_y[object_data->direction] * object_data->brightness) << 7) + (rand() & 0x7FFF);
    random_value = rand();
    lowered_z = position->z.v + 0xFFFE0000;
    position->z.v = lowered_z - (random_value & 0xFFF);
    object_data->brightness -= 8;
    if ((object_data->brightness <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(object_data);
    }
}

/* Creates a shaded point effect at a randomized offset from its owner with the supplied color and
 * brightness. */
void spawn_jittered_shaded_point(
    ObjectNodeHeader *source_obj,
    s16 value_34,
    s32 value_28,
    s16 value_52,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset)
{
    u32 color = value_28;
    ObjectNodeHeader *object_fields;
    PointRecord *fields;
    s32 x_jitter;
    s32 y_jitter;
    s32 z_jitter;
    s16 x_bias;
    s16 y_bias;
    s16 z_bias;
    s16 x_pos;
    s16 y_pos;
    s16 z_pos;
    void *init_data;
    ObjectPosition *x_dest;
    ObjectPosition *y_dest;
    ObjectPosition *z_dest;

    object_fields = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source_obj->next);
    if (object_fields != NULL) {
        object_fields->update_callback = advance_randomized_motion_and_complete;
        x_jitter = rand() & 0x1F;
        x_pos = source_obj->position->x.w.i;
        x_dest = object_fields->position;
        x_pos += x_jitter;
        x_bias = x_offset - 0x10;
        x_pos += x_bias;
        x_dest->x.w.i = x_pos;

        y_jitter = rand() & 0x1F;
        y_pos = source_obj->position->y.w.i;
        y_dest = object_fields->position;
        y_pos += y_jitter;
        y_bias = y_offset - 0x10;
        y_pos += y_bias;
        y_dest->y.w.i = y_pos;

        z_jitter = rand();
        init_data = append_linked_shaded_point_packets;
        z_pos = source_obj->position->z.w.i;
        z_jitter &= 0x1F;
        fields = NODE_BODY(object_fields);
        z_dest = object_fields->position;
        z_pos += z_jitter;
        z_bias = z_offset - 0x10;
        z_pos += z_bias;
        z_dest->z.w.i = z_pos;
        fields->direction = value_34;
        fields->brightness = value_52;
        register_node(object_fields, init_data);
        fields->color = color;
    }
}

/* Projects an effect quad, clips it by depth and screen bounds, and queues a colored textured polygon. */
void project_and_queue_textured_quad(FlameStripPiece *quad, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    GpuContext *packet_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    ShadedSpriteQuadPacket *packet;
    void *packet_data;
    SpritePartTexture *texture;
    s32 ot_index;
    u16 draw_flags;
    u8 tex_flags;
    MATRIX matrix;

    GpuContext *context = g_game_work.draw_buffer;

    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;
    scratch->uv_u_start = texture->u0;
    scratch->uv_v_start = texture->v0;
    scratch->uv_u_extent = texture->width;
    scratch->uv_v_extent = texture->height;
    packet_context = g_game_work.draw_buffer;
    packet_data = packet_context->packetCursor;
    packet = packet_data;
    packet_context->packetCursor = packet_data + 0x34;

    scratch->vertices[0].vx = quad->vertices[0][0];
    scratch->vertices[1].vx = quad->vertices[1][0];
    scratch->vertices[2].vx = quad->vertices[2][0];
    scratch->vertices[3].vx = quad->vertices[3][0];
    scratch->vertices[0].vy = quad->vertices[0][1];
    scratch->vertices[1].vy = quad->vertices[1][1];
    scratch->vertices[2].vy = quad->vertices[2][1];
    scratch->vertices[3].vy = quad->vertices[3][1];
    scratch->vertices[0].vz = quad->vertices[0][2];
    scratch->vertices[1].vz = quad->vertices[1][2];
    scratch->vertices[2].vz = quad->vertices[2][2];
    scratch->vertices[3].vz = quad->vertices[3][2];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1,
                             (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if ((((u16)(packet->x0 + 0x20) < 0x181) &&
             ((u16)(packet->y0 + 0x20) < 0x121)) |
            (((u16)(packet->x1 + 0x20) < 0x181) &&
             ((u16)(packet->y1 + 0x20) < 0x121)) |
            (((u16)(packet->x2 + 0x20) < 0x181) &&
             ((u16)(packet->y2 + 0x20) < 0x121)) |
            (((u16)(packet->x3 + 0x20) < 0x181) &&
             ((u16)(packet->y3 + 0x20) < 0x121))) {
            sprite->flags &= ~SPRITE_OFFSCREEN;

            scratch->uv_u_extent += scratch->uv_u_start;
            if (scratch->uv_u_extent & 0x100) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start;
            if (scratch->uv_v_extent & 0x100) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_start <<= 8;
            scratch->uv_v_extent <<= 8;

            if (sprite->clut) {
                if (scratch->render_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = sprite->clut;
                } else {
                    packet->tex0.halves.attr = sprite->clut +
                                              texture->clut;
                }
            } else {
                packet->tex0.halves.attr = texture->clut;
            }

            packet->tex0.halves.uv = scratch->uv_v_start +
                                      scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start +
                                       scratch->uv_u_extent;

            if (sprite->tpage_abr) {
                packet->tex1.halves.attr = sprite->tpage_abr +
                                           (texture->tpage & (0xFFFF & ~BLEND_MASK));
            } else {
                packet->tex1.halves.attr = texture->tpage;
            }

            packet->tex2.halves.uv = scratch->uv_v_extent +
                                       scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent +
                                       scratch->uv_u_extent;

            if (packet->x0 > packet->x3) {
                packet->tex1.bytes.u--;
                packet->tex3.bytes.u--;
            }
            if (packet->y0 > packet->y3) {
                packet->tex2.bytes.v--;
                packet->tex3.bytes.v--;
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;

            SetPolyGT4(packet);

            tex_flags = texture->code;
            sprite->color.c.code = tex_flags;
            draw_flags = scratch->render_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.code = (draw_flags & SPRITE_SEMI_TRANS) ?
                    (tex_flags | GPU_CODE_SEMI_TRANS) : (tex_flags & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.c.code |= sprite->color.c.code;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
        }
    }

    PopMatrix();
}


/* Traverses linked effect nodes and projects each node's textured quad into render packets. */
s32 project_textured_quad_chain(FlameStripPiece *initial_state, ObjectPosition *position, SpriteFrameState *sprite) {
    FlameStripPiece *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        project_and_queue_textured_quad(state, position, sprite, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            return 0;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/*
 * Decrements the 16-bit lifetime and sets local and global removal flags when the signed result is
 * zero or negative.
 */
void tick_effect_lifetime(FlameStripPiece *piece) {
    piece->remaining_ticks--;
    if (piece->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(piece);
    }
}

/* Fades a four-strip textured effect, emits randomized particles, and flags it for removal on timeout. */
void update_fading_four_strip_effect(FlameRingSegment *effect, ObjectPosition *origin, SpriteFrameState *sprite)
{
    u16 phase_bits;
    s16 strip_index;
    s16 vertex_index;
    s16 next_vertex;
    s16 row_index;
    s16 next_row;
    s16 axis_index;
    s16 next_axis;
    s16 top;
    s16 bottom;
    s32 fade_level;
    s32 random_offset;
    s32 particle_variant;
    s32 particle_strength;
    ObjectNodeHeader *strip_obj;
    ObjectNodeHeader *init_obj;
    FlameStripPiece *strip_data;
    SpriteFrameState *render_ctl;
    ObjectPosition *position;
    u8 *frame_data;
    void *callback;

    phase_bits = effect->phase;
    switch (effect->phase) {
    case 0: {
        sprite->color.c.r = ((effect->red *
            (0x32 - effect->remaining_ticks)) / 10);
        sprite->color.c.g = ((effect->green *
            (0x32 - effect->remaining_ticks)) / 10);
        fade_level = 0x32 - effect->remaining_ticks;
        sprite->color.c.b = (effect->blue * fade_level) / 10;
        if (effect->remaining_ticks < 0x29) {
            effect->phase++;
        }
        break;
    }
    case 1: {
        if (effect->remaining_ticks < 0xC) {
            effect->phase = phase_bits + 1;
        }

        if (rand() & 1) {
            particle_variant = rand() & 7;
            particle_strength = rand() & 0xFF;
            particle_strength |= 0x80;
            random_offset = rand();
            spawn_jittered_shaded_point(NODE_HEADER(effect), particle_variant, 0xF0, particle_strength,
                effect->vertices[0][0], effect->vertices[0][1],
                -0x70 - (random_offset & 0x1F));
        } else {
            particle_variant = rand() & 7;
            particle_strength = rand() & 0xFF;
            particle_strength |= 0x80;
            random_offset = rand();
            spawn_jittered_shaded_point(NODE_HEADER(effect), particle_variant, 0xF0, particle_strength,
                effect->vertices[0][0], effect->vertices[0][1],
                -0x40 - (random_offset & 0x1F));
        }
        break;
    }
    case 2: {
        sprite->color.c.r = (effect->red * effect->remaining_ticks) / 10;
        sprite->color.c.g = (effect->green * effect->remaining_ticks) / 10;
        sprite->color.c.b = (effect->blue * effect->remaining_ticks) / 10;
        break;
    }
    }

    effect->texture_tick++;
    for (strip_index = 0; strip_index < 4; strip_index++) {
        strip_obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (strip_obj != 0) {
            init_obj = strip_obj;
            callback = project_textured_quad_chain;
            strip_data = NODE_BODY(strip_obj);
            strip_data->remaining_ticks = 1;
            strip_data->unk_1C = 1;
            strip_obj->update_callback = tick_effect_lifetime;
            register_node(init_obj, callback);

            render_ctl = strip_obj->sprite;
            render_ctl->tpage_abr = BLEND_ADD;
            render_ctl->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            position = strip_obj->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v;

            render_ctl = strip_obj->sprite;
            render_ctl->scale_x = render_ctl->scale_y = ONE;
            render_ctl->color.c.r = render_ctl->color.c.g = render_ctl->color.c.b = COLOR_NEUTRAL_LEVEL;

            vertex_index = 0;
            do {
                strip_data->colors[vertex_index].c.r = sprite->color.c.r;
                strip_data->colors[vertex_index].c.g = sprite->color.c.g;
                strip_data->colors[vertex_index].c.b = sprite->color.c.b;
                next_vertex = vertex_index + 1;
                vertex_index = next_vertex;
            } while (next_vertex < 4);

            if (strip_index == 3) {
                strip_data->colors[0].c.r = strip_data->colors[0].c.g = strip_data->colors[0].c.b =
                    strip_data->colors[1].c.r = strip_data->colors[1].c.g =
                    strip_data->colors[1].c.b = 0;
            }

            render_ctl->depth_bias = 0;
            memcpy(strip_data->texture_entry, flame_strip_sprite_source, 12);
            frame_data = strip_data->texture_entry;
            render_ctl->source = frame_data;
            frame_data[8] += effect->texture_offset * 4;
            frame_data = render_ctl->source;
            frame_data[9] += (effect->texture_tick & 3) * 8;

            row_index = 0;
            do {
                axis_index = 0;
                do {
                    strip_data->vertices[row_index][axis_index] =
                        effect->vertices[row_index][axis_index];
                    next_axis = axis_index + 1;
                    axis_index = next_axis;
                } while (next_axis < 3);
                next_row = row_index + 1;
                row_index = next_row;
            } while (next_row < 4);

            top = 0 - ((strip_index + 1) * 0x10);
            bottom = 0 - (strip_index * 0x10);
            strip_data->vertices[1][2] = top;
            strip_data->vertices[0][2] = top;
            strip_data->vertices[3][2] = bottom;
            strip_data->vertices[2][2] = bottom;
        }
    }

    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates sixteen colored ring segments around the supplied position, each with a fading strip callback. */
void create_sixteen_segment_ring(ActorRecord *actor, ObjectPosition *center, SpriteFrameState *unused_sprite)
{
    s16 segment_index;
    void (*update_callback)(FlameRingSegment *, ObjectPosition *, SpriteFrameState *);
    s32 base_level;

    segment_index = 0;
    update_callback = update_fading_four_strip_effect;
    base_level = 32;
    for (; segment_index < 16; segment_index++) {
        ObjectNodeHeader *entity;
        FlameRingSegment *body_storage;
        FlameRingSegment *sub;
        ObjectPosition *position;
        SpriteFrameState *prim;
        s32 angle;
        s32 next_angle;
        s16 radial_offset;
        u16 prim_flags;
        u16 *prim_flags_ptr;
        ObjectNodeHeader *setup_entity;
        s32 trig_angle;
        s32 trig_value;

        entity = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (entity == 0) {
            continue;
        }

        body_storage = NODE_BODY(entity);
        sub = body_storage;
        setup_entity = entity;
        sub->remaining_ticks = 50;
        sub->source_action_timer = actor->action_timer;
        entity->update_callback = update_callback;
        register_node(setup_entity, project_sprite_chain);

        prim = entity->sprite;
        prim_flags_ptr = &prim->flags;
        prim_flags = *prim_flags_ptr;
        prim_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        *prim_flags_ptr = prim_flags;
        prim->tpage_abr = base_level;
        prim_flags |= 0x80;
        *prim_flags_ptr = prim_flags;

        position = entity->position;
        position->x.v = center->x.v;
        next_angle = (segment_index + 1) << 8;
        position->y.v = center->y.v;
        position->z.v = center->z.v;

        sub->vertices[1][2] = -64;
        sub->vertices[0][2] = -64;
        sub->vertices[3][2] = 0;
        sub->vertices[2][2] = 0;

        trig_value = rcos(next_angle);
        angle = segment_index << 8;
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->vertices[2][0] = radial_offset;
        sub->vertices[0][0] = radial_offset;

        trig_value = rcos(trig_angle);
        trig_angle = next_angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->vertices[3][0] = radial_offset;
        sub->vertices[1][0] = radial_offset;

        trig_value = rsin(trig_angle);
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->vertices[2][1] = radial_offset;
        sub->vertices[0][1] = radial_offset;

        trig_value = rsin(trig_angle);
        radial_offset = (trig_value * 24) >> 12;
        sub->vertices[3][1] = radial_offset;
        sub->vertices[1][1] = radial_offset;

        prim = entity->sprite;
        prim->color.c.r = COLOR_NEUTRAL_LEVEL;
        prim->scale_x = prim->scale_y = ONE;
        prim->color.c.g = base_level;
        prim->color.c.b = base_level;
        sub->red = prim->color.c.r;
        sub->green = prim->color.c.g;
        sub->blue = prim->color.c.b;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_to_begin_flame_replacement(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_to_begin_flame_replacement;
    entity_data->action_id = kind;
    entity_data->action_phase = 0;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        entity_data->action_callback.handler = 0;
        entity_data->action_id = kind;
        entity_data->action_phase = 0;
        entity_load_phase = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void fade_flame_transition_tint(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *colors = &g_game_work;
    u16 frame_count;

    if (entity->phase == 0) {
        flame_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(entity));
            entity->ticks = 0x10;
            entity->phase++;
        }

        frame_count = entity->ticks++;
        if ((frame_count & 3) == 1) {
            flame_sprite_vertex_y_offset[0]++;
            return;
        }
    } else {
        colors->view.tint.parts.r += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.r) / entity->ticks;
        colors->view.tint.parts.g += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.g) / entity->ticks;
        colors->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - colors->view.tint.parts.b) / entity->ticks;

        entity->ticks--;
        if (entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void update_flame_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 status;
    ActorEffectColor *target_color;
    GameWork *scene_color = &g_game_work;
    SpriteFrameState *model_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *model;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(flame_image_commands, flame_image_load_done, 0);
        body->tail.scratch.flame.unk_BA = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (flame_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(flame_image_commands, flame_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        flame_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, flame_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = flame_cue_seek_done[0];
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        scene_color->view.tint.parts.r +=
            (target_color->r - scene_color->view.tint.parts.r) / body->action_timer;
        scene_color->view.tint.parts.g +=
            (target_color->g - scene_color->view.tint.parts.g) / body->action_timer;
        scene_color->view.tint.parts.b +=
            (target_color->b - scene_color->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY:
    {
        s16 effect_index;
        ObjectPosition *effect_position;
        s32 position_z;

        node = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = fade_flame_transition_tint;
        register_node(node, project_flame_sprite_chain);
        flame_transition_object = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        effect_position = node->position;
        position_z = position->z.v;
        flame_sprite_vertex_y_offset[0] = -12;
        effect_position->z.v = position_z;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, dungeon_resource_buffer.image_pack + flame_transition_effect_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_sixteen_segment_ring(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = flame_transition_object;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 0x10;
            body->action_phase++;
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, flame_transition_sprite_source[0], flame_sprite_vertex_y_offset[0], &monster_replacement_complete) == 0) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->creature.target = load_and_replace_actor(sprite, actor);
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        model = actor->creature.target;
        model_sprite = NODE_HEADER(model)->sprite;
        direction = VIEW_DIRECTION(model->creature.facing);
        direction_frames = model_sprite->frameTable;
        set_sprite_group_frame(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->creature.target->creature.facing = actor->creature.action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.pending_turn_updates = 0;
        return;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_flame_actions when it returns
 * positive.
 */
void finish_flame_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}

/*
 * Runs check_grounded_and_enable_hover and installs dispatch_flame_actions when it returns
 * positive.
 */
void finish_flame_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}
