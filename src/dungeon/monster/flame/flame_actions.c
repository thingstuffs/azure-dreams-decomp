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

void * (*const resource06_slot0_entry0)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id) = spawn_flame_slot_g;
void (*const resource06_slot0_entry1)(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *entity) = update_flame_motion_and_facing;

/* Creates a Flame actor with three child display objects and initializes its status and tile placement. */
void *spawn_flame_slot_g(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    ActorRecord *slot_base;
    ActorRecord *child_slot;
    s32 entry_id_fixed;
    SpriteFrameState *part_b;
    ActorRecord *work;
    s8 saved_x;
    s8 saved_y;
    s32 setup_value;
    s32 work_flags;
    s32 allocation_flags;
    s32 entry_id;
    s32 entry_mode;
    s32 child_index;
    u8 *slot;
    s32 entry_index;

    work = 0;
    allocation_flags = 0x112;
    saved_x = tile_x;
    saved_y = tile_y;
    obj = allocate_list_node(allocation_flags, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_flame_motion_and_facing;
        work->species = MONSTER_FLAME;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = part_id;
        part_b = obj->sprite;
        slot_base = work;
        kind = kind_flags & 3;
        part_b->frameTable = flame_direction_frames;
        part_b->tile_x = saved_x;
        part_b->tile_y = saved_y;

        if (kind == 1) {
            setup_value = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = setup_value;
            work->flags1C = work_flags;
        } else if (kind >= 2) {
            setup_value = work->flags14 | ACTOR_CLASS_ENABLED;
            work_flags = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = setup_value;
            work->flags1C = work_flags;
        } else {
            if ((s16)(kind_flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    setup_value = generate_random_value();
                    if (setup_value & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, 1,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = flame_alt_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b,(s16)(kind_flags));

        child_index = 0;
        entry_id_fixed = 0x00190000;
        slot = (u8 *)slot_base;
        slot_base->action_id = ACTOR_STATE_NONE;
        slot_base->route_room = -1;
        slot_base->action_callback.handler = dispatch_flame_actions;
        work->flags1C |= ACTOR_HOVERING;
        slot_base->height_offset.parts.high = -24;
        slot_base->action_count = 3;
        do {
            ObjectNodeHeader *child_obj;

            child_obj = allocate_list_node(274, &scene_object_list_anchor.next);
            ((ActorRecord *)slot)->action_data.address = child_obj;
            if (child_obj != 0) {
                BlockSpriteBody *child_work = NODE_BODY(child_obj);

                if (child_index != 0) {
                    child_work->entry_count = 1;
                } else {
                    child_work->entry_count = 2;
                }
                entry_index = 0;
                if (entry_index < child_work->entry_count) {

                    s32 child_id_fixed;

                    child_slot = slot;
                    child_id_fixed = entry_id_fixed;

                    do {
                        SpriteFrameState *entry = &child_work->entries[entry_index];
                        ObjectNodeHeader *callback_obj;
                        struct SpriteBundle **field_value;

                        field_value = part_b->animation_resource;
                        entry->color.word = 0x00C0C0C0;
                        entry_id = child_id_fixed >> 16;
                        entry->animation_resource = field_value;
                        entry_mode = 0;
                        callback_obj = child_slot->action_data.address;
                        callback_obj->update_callback = advance_block_sprite_entries;
                        setup_value = entry->flags;
                        setup_value |= 0xC;
                        entry->flags = setup_value;
                        select_sprite_entry(entry, entry_id, entry_mode);

                        entry->tpage_abr = 96;
                        entry->clut = part_b->clut - 128;
                        child_work->source_id = child_index + 1;
                        set_animation_child_source(part_b, child_texture_entries, child_work->source_id);
                        child_work->owner_flags = &obj->flags;
                    } while (++entry_index < child_work->entry_count);
                }
            }
            entry_id_fixed += 0x10000;
            slot += 4;
        } while (++child_index < slot_base->action_count);
        slot_base->action_state_flags |= 0x2000;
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

    part_base = actor->action_data.address;
    global_flags = status->flags;
    model_state = NODE_BODY(part_base);

    sprite_data = model_state->entries;
    if (global_flags & 0x2000) {
        callback = actor->action_callback.handler;
        if (callback == dispatch_flame_actions) {
            callback(actor, motion, sprite, actor);
        } else {
            actor->movement_queue_state &= 0x7F;
        }
    } else {

        state_index = (s8)((u8)actor->pending_turn_updates);
        if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) == 0) {
            ActorActionHandler actor_callback;

            actor_callback = actor->action_callback.handler;
            if (actor_callback != 0) {
                actor_callback(actor, motion, sprite, actor);
            }
            flame_callbacks[actor->action_id](actor, motion, sprite, actor);

            if ((s16)state_index != actor->pending_turn_updates) {
                try_move_actor_to_valid_position(actor, motion, sprite, actor);
            }

            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;

            if (!(actor->flags1C & ACTOR_HOVERING) &&
                !(actor->action_state_flags & 8)) {
                motion->velocity_z.v += actor->fall_ticks * 0x14000;
                actor->fall_ticks++;
            } else {
                actor->fall_ticks = 0;
            }
            actor->height_offset.value += motion->velocity_z.v;

            if (subject->flags1C & ACTOR_ASLEEP) {
                if (actor->action_state_flags & 0x4000) {
                    sprite_data[0].color.word = sprite_data[1].color.word = 0x00808080;
                } else if (sprite_data[0].color.c.r >= 8) {
                    sprite_data[1].color.word += 0xFFF7F7F8;
                    sprite_data[0].color.word = sprite_data[1].color.word;
                }

                if (sprite_data[0].flags & SPRITE_ANIM_DONE) {
                    if (sprite_data[0].color.c.r < 8 ||
                        (actor->action_state_flags & 0x4000)) {
                        u16 actor_flags = actor->action_state_flags;

                        if (!(actor_flags & 0x8000)) {
                            actor->action_state_flags = actor_flags | 0xC000;
                            model_state->flags |= 0x8000;
                            actor->action_work.parts.ticks =
                                (rand() & 7) + 0x10;
                        }
                    }
                }

                sprite_index = 0;
                if (--actor->action_work.parts.ticks == 0) {
                    actor->action_state_flags &= 0x7FFF;
                    model_state->flags &= 0x7FFF;
                    if (model_state->entry_count > 0) {
                        do {
                            select_sprite_entry(&sprite_data[sprite_index], 0x1C, 0);
                            sprite_index++;
                        } while (sprite_index < model_state->entry_count);
                    }
                }
            } else {
                if (sprite_data[0].color.c.r >= 0x80) {
                    sprite_data[0].color.word = sprite_data[1].color.word = 0x00808080;
                } else {
                    sprite_data[1].color.word += 0x00080808;
                    sprite_data[0].color.word = sprite_data[1].color.word;
                }

                if (actor->action_state_flags & 0x4000) {
                    actor->action_state_flags &= 0x3FFF;
                    model_state->flags &= 0x7FFF;
                }

                if (actor->action_state_flags & 0x1000) {
                    select_sprite_entry(sprite_data, 0x1D, 0);
                    select_sprite_entry(&sprite_data[1], 0x1D, 0);
                    actor->action_state_flags &= 0xEFFF;
                } else if ((actor->action_state_flags & 0x2000) &&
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
                s32 view_angle;

                view_angle =
                    g_game_work.view.camera_rotation.parts.viewAngle + subject->facing + 0x100;
                state_index = (view_angle >> 9) & 7;

                if (actor->sprite_direction != (view_dir = (s16)state_index)) {
                    u8 *facing_frames = sprite->frameTable;
                    select_indirect_table_entry(sprite,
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
                    apply_monster_koyaw_data(subject->flags1C, &sprite->color.c.r);
                }

                if (!(subject->flags1C & ACTOR_PARALYZED)) {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                        advance_sprite_animation_and_textures(sprite);
                    }
                } else {
                    sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
                    subject->flags1C &= ~ACTOR_HOVERING;
                }

                subject->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
                subject_flags = subject->flags1C;

                if (subject_flags & ACTOR_HOVERING) {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                        sprite->frameTable == flame_direction_frames) {
                        u16 bob_frame = actor->tail.scratch.flame.bob_frame++;
                        actor->tail.scratch.flame.bob_offset.value +=
                            rsin((s16)bob_frame * 0xAA) << 5;
                    }

                    if (!(actor->action_state_flags & 8)) {
                        ground_offset = (s16)(sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->ground_height - 0x20) -
                                              subject->ground_height);
                        height_offset = actor->height_offset.parts.high;
                        height_raw = actor->height_offset.parts.high;
                        height_limit = ground_offset - 0x18;
                        if (height_limit < height_offset) {

                            new_height = height_raw - 8;
                            actor->height_offset.parts.high = new_height;
                            subject_flags = subject->flags1C;
                        } else {
                            height_limit = ground_offset;
                            height_limit -= 0x20;
                            height_limit = height_offset < height_limit;
                            if (height_limit) {
                                new_height = height_raw + 8;
                                actor->height_offset.parts.high = new_height;
                            }
                            subject_flags = subject->flags1C;
                        }
                    } else {
                        subject_flags = subject->flags1C;
                    }
                } else {
                    s32 reset_bob_offset;
                    s16 reset_ground_height;
                    s16 reset_floor_offset;

                    reset_bob_offset = actor->tail.scratch.flame.bob_offset.value;
                    actor->tail.scratch.flame.bob_frame = 0;
                    actor->tail.scratch.flame.bob_offset.value = 0;
                    actor->height_offset.value -= reset_bob_offset;
                    if (!(actor->action_state_flags & 8)) {
                        reset_ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->ground_height - 0x20);
                        reset_floor_offset = (s16)(reset_ground_height - subject->ground_height);
                        if (reset_floor_offset < actor->height_offset.parts.high) {
                            actor->height_offset.parts.high = reset_floor_offset;
                            actor->fall_ticks = 0;
                            motion->velocity_z.v = 0;
                            subject->flags1C |= ACTOR_GROUNDED;
                        }
                    }
                    subject_flags = subject->flags1C;

                }
            } else {
                if (entity_flags & SPRITE_ANIM_PAUSED) {
                    sprite->flags = entity_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
                } else {
                    sprite->flags = entity_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
                }

                subject->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
                subject_flags = subject->flags1C;

                if (!(subject_flags & ACTOR_HOVERING)) {

                    bob_offset = actor->tail.scratch.flame.bob_offset.value;
                    actor->tail.scratch.flame.bob_frame = 0;
                    actor->tail.scratch.flame.bob_offset.value = 0;
                    actor->height_offset.value -= bob_offset;
                    if (!(actor->action_state_flags & 8)) {
                        ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->ground_height - 0x20);
                        floor_offset = (s16)(ground_height - subject->ground_height);
                        if (floor_offset < actor->height_offset.parts.high) {
                            actor->height_offset.parts.high = floor_offset;
                            actor->fall_ticks = 0;
                            motion->velocity_z.v = 0;
                            subject->flags1C |= ACTOR_GROUNDED;
                        }
                    }
                    subject_flags = subject->flags1C;
                } else {
                    if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                        sprite->frameTable == flame_direction_frames) {
                        u16 bob_frame = actor->tail.scratch.flame.bob_frame++;
                        actor->tail.scratch.flame.bob_offset.value +=
                            rsin((s16)bob_frame * 0xAA) << 5;
                    }

                    if (!(actor->action_state_flags & 8)) {
                        ground_offset = (s16)(sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            subject->ground_height - 0x20) -
                                              subject->ground_height);
                        height_offset = actor->height_offset.parts.high;
                        height_raw2 = actor->height_offset.parts.high;
                        height_limit = ground_offset - 0x18;
                        if (height_limit < height_offset) {
                            new_height = height_raw2 - 8;
                            actor->height_offset.parts.high = new_height;
                        } else {
                            height_limit = ground_offset;
                            height_limit -= 0x20;
                            height_limit = height_offset < height_limit;
                            if (height_limit) {
                                new_height = height_raw2 + 8;
                                actor->height_offset.parts.high = new_height;
                            }
                        }
                    }
                    subject_flags = subject->flags1C;
                }
            }
            if (subject_flags & ACTOR_REFRESH_GROUND) {
                subject->flags1C = subject_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
                ground_height = sample_terrain_surface_height(tile_center((u8)sprite->tile_x),
                    tile_center(sprite->tile_y),
                                       subject->ground_height - 0x20);
                if (ground_height < 0x200) {
                    actor->height_offset.parts.high +=
                        subject->ground_height - ground_height;
                    subject->ground_height = ground_height;
                }
            }

            motion->z.w.i = subject->ground_height +
                                      actor->height_offset.parts.high -
                                      actor->tail.scratch.flame.bob_offset.halves.high;
            sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
        }
    }

}

/* Selects movement, attacks, and spells from actor status, MP, and its position relative to the player. */
void dispatch_flame_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature) {
    u16 distance;
    s8 room_id;
    u16 behavior_flags;

    if (g_dungeon_status.flags & 0x1000) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_flame_path_step(actor, position, sprite, creature);
        return;
    }

    if (creature->mp == 0) {
        u8 *animation_table;

        advance_actor_pending_action(actor, position, sprite, creature);
        if (sprite->frameTable == flame_alt_direction_frames) {
            return;
        }
        animation_table = flame_frame_set_1;
        sprite->frameTable = animation_table;
        select_sprite_entry(sprite,
            animation_table[VIEW_DIRECTION(creature->facing)],
            0);
        return;
    }

    if (creature->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == flame_alt_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            creature->flags1C &= ~0x40000;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, flame_frame_set_1) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        void *current_animation;
        u8 *animation_table;

        if (creature->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, creature);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        current_animation = sprite->frameTable;
        animation_table = flame_direction_frames;
        if (current_animation != animation_table) {
            sprite->frameTable = animation_table;
            select_sprite_entry(sprite,
                animation_table[VIEW_DIRECTION(creature->facing)],
                0);
            sprite->frame_ticks = 1;
            actor->tail.scratch.flame.bob_offset.halves.high = 0;
            actor->tail.scratch.flame.bob_frame = 0;
        }

        creature->flags1C |= ACTOR_HOVERING;
        actor->action_state_flags &= 0xFFF7;

        if (creature->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, flame_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (creature->flags1C & ACTOR_LIFTED) {
            s16 adjusted_offset;

            begin_actor_move_to_target_facing(actor, position, sprite, creature);
            adjusted_offset = actor->height_offset.parts.high - actor->tail.scratch.flame.bob_offset.halves.high;
            actor->tail.scratch.flame.bob_offset.halves.high = 0;
            actor->tail.scratch.flame.bob_frame = 0;
            actor->height_offset.parts.high = adjusted_offset;
            update_flame_parent_motion(actor, position, sprite, creature);
            return;
        }

        if (can_entity_gain_level(creature) != 0) {
            if (process_selected_actor_record(actor, position, sprite, creature) != 0) {
                wait_for_flame_action_slot(actor, position, sprite, creature);
            }
        }
    }

    room_id = ((s8)find_active_rect_containing_point(sprite->tile_x, sprite->tile_y));
    sprite->room_index = room_id;

    if (creature->pending_turn_updates > 0) {
        if (creature->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(creature);
            return;
        }
        if ((sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {
            u32 behavior_index;

            if (!(creature->action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & 0x2000) {
                    if (check_entity_relation(creature,
                            NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (relink_flame_path(actor, position, sprite, 0) == 0) {
                    return;
                }
                behavior_flags = creature->action_flags | ACTOR_ACTION_AUTOMATIC;
                creature->action_flags = behavior_flags;
                if (!(behavior_flags & ACTOR_ACTION_PENDING)) {
                    choose_flame_move(actor, position, sprite, creature);
                    return;
                }
            }

            behavior_index = (u32)((creature->action_flags & ACTOR_ACTION_CODE_MASK) - 1);

            switch (behavior_index) {
            case TURN_ACTION_ATTACK - 1:
            case TURN_ACTION_SPECIAL - 1:
                if ((s16)try_flame_attack(actor, position, sprite, creature) != 0) {
                    return;
                }
                begin_flame_attack(actor, position, sprite, creature);
                return;

            case TURN_ACTION_COMBINED_1 - 1:
            case TURN_ACTION_COMBINED_2 - 1:
            case TURN_ACTION_COMBINED_3 - 1:
            {
                ActorRecord *player;
                s16 facing_angle;

                facing_angle = ((s16)get_rounded_facing_and_rounding_flag((s16)sprite->tile_x,(s16)sprite->tile_y,(s16)(reference_tile_object.tile_x),(s16)(reference_tile_object.tile_y),
                    &distance));
                player = primary_actor_record;
                creature->facing = facing_angle;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(actor, position, sprite, flame_spell_direction_frames, dispatch_flame_actions);
                    return;
                }
            }

            /* fallthrough */
            case TURN_ACTION_WAIT - 1:
                update_actor_status_and_mp(creature);
                return;

            case TURN_ACTION_ABILITY_1 - 1:
            case TURN_ACTION_ABILITY_2 - 1:
            case TURN_ACTION_ABILITY_3 - 1:
                begin_actor_spell_action(actor, position, sprite, flame_spell_direction_frames, dispatch_flame_actions);
                return;

            default:
                break;
            }
        }
        choose_flame_move(actor, position, sprite, creature);
        return;
    }

    if (!(creature->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & 2)) {
            if (!(creature->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    creature->facing = ((s16)get_rounded_facing_and_rounding_flag((s16)sprite->tile_x,(s16)sprite->tile_y,(s16)(reference_tile_object.tile_x),(s16)(reference_tile_object.tile_y),
                        &distance));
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

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    direction_table = sprite->frameTable;
    if (direction_table != flame_direction_frames) {
        sprite->frameTable = flame_direction_frames;
        select_sprite_entry(
            sprite,
            flame_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    tile_mask = 0x3000;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = 0x300;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    sprite->tile_x =
        actor->path_x[actor->action_param];
    sprite->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    tile_mask = 0x3000;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = 0x300;
    }
    cycle_map_cell_flags(new_x, new_y, tile_mask);

    actor->facing = ((s16)get_rounded_facing_and_rounding_flag(
        old_x, old_y, sprite->tile_x, sprite->tile_y,
        &body->action_state_flags));
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;

    if (g_dungeon_status.flags & 0x80) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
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

    if ((dungeon_flags & 0x4000) || (s8)actor_data->movement_queue_state >= 0) {
        if (actor_data->ai_mode >= 2 ||
            (s16)try_flame_attack(body, position, sprite, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(sprite, actor_data, 3, 6, &body->route_room);
    actor_flags = actor_data->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = find_adjacent_actor(actor_data, sprite->tile_x, sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                    sprite->tile_y, blocker_sprite->tile_x, blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor_data->facing = target_angle;
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
            if (!(actor_data->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor_data->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor_data->facing +=
                    (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
                actor_data->facing) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s16 target_angle;
                u16 target_x;
                u16 target_y;
                target_x = reference_tile_object.tile_x +
                    dir_step_x[(actor_data->approach_direction + (primary_actor_record->facing >> 9)) & 7];
                target_y = reference_tile_object.tile_y +
                    dir_step_y[(actor_data->approach_direction + (primary_actor_record->facing >> 9)) & 7];

                if (sprite->tile_x == target_x &&
                    sprite->tile_y == target_y) {
                    actor_data->movement_queue_state &= 0x7F;
                    return;
                }

                target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                    target_x, target_y, &body->action_state_flags);
                actor_data->facing = target_angle;
                if ((s16)check_directional_move_and_terrain(target_angle, sprite, actor_data,
                    0x20) <= 0) {
                    actor_data->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &body->action_state_flags);
                }
                if (test_neighbor_position_relation(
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
    } else if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
        blocker = probe_directional_neighbor(actor_data, sprite->tile_x, sprite->tile_y,
            actor_data->facing);
        if (blocker != 0 &&
            (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
            get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->facing >> 9) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                        actor_data->ground_height - 0x20) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }

        if (actor_data->flags1C & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &reference_tile_object;
            actor_data->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (test_neighbor_position_relation(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->facing >> 9) & 0xFFFF, sprite->tile_x, sprite->tile_y,
                                actor_data->ground_height - 0x20) != 0) {
                        actor_data->movement_queue_state &= 0x7F;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target(sprite, body->route_room, actor_data,
                          &body->action_state_flags);
        }
    }

    turn_index = 0;

    do {
        facing_or_flags = actor_data->facing;
        if (body->action_state_flags & 2) {
            trial_angle = facing_or_flags - actor_turn_angle_offsets[turn_index];
        } else {
            trial_angle = actor_data->facing + actor_turn_angle_offsets[turn_index];
        }

        if ((s16)check_directional_move_and_terrain((s16)trial_angle, sprite, actor_data, 0x20) > 0) {
            short *x_step;

            if (turn_index >= 3 && limit_detour != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }

            actor_data->facing = trial_angle;
            actor_data->path_x[actor_data->movement_queue_state & 0x7F] =
                sprite->tile_x;
            actor_data->path_y[actor_data->movement_queue_state & 0x7F] =
                sprite->tile_y;
            actor_data->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                sprite->tile_x, sprite->tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            x_step = dir_step_x;
            step_offset = (actor_data->facing >> 9) & 7;
            x_step += step_offset;
            sprite->tile_x += *x_step;
            sprite->tile_y += dir_step_y[step_offset];

            cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if (turn_index == 0 &&
            (reference_tile_object.tile_x != sprite->tile_x ||
                reference_tile_object.tile_y != sprite->tile_y)) {
            if (check_entity_relation(actor_data,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                /* BYTES: the loop that runs once is needed to match the original; the plain statement does not. */
                do {
                    return;
                } while (0);
            }
        }

        turn_index++;
    } while (turn_index < 8);

    if (turn_index >= 8) {
        s32 progress = actor_data->movement_queue_state;
        progress &= 0x7F;
        actor_data->movement_queue_state = progress;
        facing_or_flags = actor_data->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor_data->action_flags = facing_or_flags;
        update_actor_status_and_mp(actor_data);
        return;
    }

    actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor_data->pending_turn_updates--;
    g_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor_data->pending_turn_updates == 0) {
        actor_data->movement_queue_state &= 0x7F;
        return;
    }

    turn_index = sample_terrain_surface_height(tile_center(sprite->tile_x),
        tile_center(sprite->tile_y), actor_data->ground_height - 0x20);
    if (turn_index < 0x200) {
        actor_data->ground_height = turn_index;
    }
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s32 try_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *neighbor;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->movement_queue_state;
    actor_flags &= 0x7F;
    actor->movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (status_flags & 8)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + 0x40) >= 0x81U) {
        return 0;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
        sprite->frameTable = flame_direction_frames;
        select_sprite_entry(sprite, (flame_direction_frames)[VIEW_DIRECTION(actor->facing)], 0);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}


/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            sprite->frameTable = flame_frame_set;
            select_sprite_entry(sprite, flame_frame_set[VIEW_DIRECTION(actor->facing)], 0);
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
            body->action_state_flags |= 8;
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
    }
}

/* Relinks actor state, updates status or movement as needed, and reports whether a new action may start. */
s16 relink_flame_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = (s16)relink_entity_and_clear_high_flag(position, secondary_context, entity, 3, 6, &entity->route_room);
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
        entity->movement_queue_state &= 0x7F;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state &= 0x7F;
        if ((g_dungeon_status.flags & 8) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}

/*
 * Spends MP and advances status timers when movement completes, resuming the actor handler only
 * after a positive signed floor-trap check. Sets the secondary timer to -0x20 under dungeon flag
 * 0x80 during movement or after an accepted trap check. /
 */
void finish_flame_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_flame_actions;
            if (g_dungeon_status.flags & 0x80) {
                body->height_offset.parts.high = -0x20;
            }
        }
    } else if (g_dungeon_status.flags & 0x80) {
        body->height_offset.parts.high = -0x20;
    }
}

/*
 * Runs update_linked_actor_motion and installs dispatch_flame_actions only when it succeeds
 * and the signed floor-trap check returns positive.
 */
void finish_flame_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor)) {
        if ((s16)check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = dispatch_flame_actions;
        }
    }
}

/* Times an attack animation and sound, applies damage, spends MP, and restores actor movement. */
void complete_flame_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *direction_frames;

    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite,actor->facing,(s16)(1));
            return;
        }
        direction_frames = flame_frame_set;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        sprite->frameTable = direction_frames;
        select_sprite_entry(sprite,(u8)(direction_frames[VIEW_DIRECTION(actor->facing)]), 0);
        body->action_timer = 9;
        body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(0x804);
        resolve_attack_damage_and_effects(actor, sprite,actor->facing,(s16)(1));
        body->action_phase++;
        return;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(motion,(u8)sprite->tile_x,(u8)sprite->tile_y);
            spend_actor_mp(actor, 0x100);
            body->action_callback.handler = dispatch_flame_actions;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            if (actor->pending_turn_updates == 0) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
    u8 *move_data;
    ActorRecord *target;
    s8 target_x;
    s8 target_y;

    phase = body->action_phase;
    is_special = 0;
    switch (phase) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            move_kind = (actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1;
            switch (move_kind) {
            case TURN_ACTION_COMBINED_3 - 1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3 - 1:
                move_data = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2 - 1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2 - 1:
                move_data = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1 - 1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1 - 1:
                move_data = &actor->abilities[0].id;
                break;
            default:
                move_data = 0;
                break;
            }
        } else {
            move_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (move_kind) {
            case TURN_ACTION_ABILITY_3:
                move_data = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                move_data = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                move_data = &actor->abilities[0].id;
                break;
            default:
                move_data = 0;
                break;
            }
        }
        if (*move_data != 0) {
            body->action_state_flags &= 0xFF7F;
            if (is_special != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else if (item_action_definitions[*move_data].kind == SPELL_AIM_TARGET) {
                target = actor->target;
                if (target != 0) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->target_tile_x = target_sprite->tile_x;
                    actor->target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->target =
                    scan_actor_along_heading(actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->facing, 0x10);
                target_x = actor->target_tile_x;
                target_y = actor->target_tile_y;
                target_x = abs(target_x);
                target_y = abs(target_y);
                actor->target_tile_x = target_x;
                actor->target_tile_y = target_y;

            }

            body->action_state_flags |= 0x1000;
            if (create_actor_spell_effect(actor, move_data,(s16)(is_special),
                &body->action_state_flags) == 0) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x703);
            body->action_timer = 0xE;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = dispatch_flame_actions;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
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
        if ((s16)body->action_timer > 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        body->action_state_flags |= 0x80;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != flame_direction_frames) {
            sprite->frameTable = flame_direction_frames;
            select_sprite_entry(
                sprite,
                flame_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_flame_actions;
        advance_status_timers(actor);
        if (actor->pending_turn_updates > 0) {
            actor->pending_turn_updates--;
        }
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}

/* Resolves Flame's targeted spell and clears its pending action after the spell completes. */

/* Applies a value change and knockback, decelerates the actor, then recenters it and restores movement. */
void damp_flame_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 timer;
    s32 direction;
    s32 tracked_entity;

    direction = (entity->movement_facing >> 9) & 7;
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v =
            dir_step_x[direction] << 18;
        motion->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, flame_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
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
        if (entity->hp == 0) {
            body->action_phase = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(body, motion, sprite, flame_frame_set_1);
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

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - 0x20;

            motion->velocity_x.v = ((target_x - current_x) << 15) >> 1;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - 0x20;

            motion->velocity_y.v = ((target_y - current_y) << 15) >> 1;
            motion->velocity_x.v += motion->velocity_x.v >> 1;
            motion->velocity_y.v += motion->velocity_y.v >> 1;
        }
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_entity = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & 0x7FFFFFFF;
        }
        body->action_callback.handler = dispatch_flame_actions;
        return;

    default:
        return;
    }
}

/* Fades the actor and its child sprites after defeat, awards experience, clears tile occupancy, and
 * unlinks it. */
void fade_sprites_and_remove_entity(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity)
{
    u8 state;
    BlockSpriteBody *sprite_group;
    s32 sprite_index;
    s32 group_index;

    state = actor->action_phase;
    sprite_group = 0;
    switch (state) {
    case ACTOR_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        actor->action_phase = ACTOR_DEFEAT_ANNOUNCE;
                        /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
    {
        s32 entity_flags;
        u8 *group_cursor;
        u32 white_rgb;
        SpriteFrameState *group_sprite;

        entity_flags = entity->flags14;
        if (entity_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        play_sound_if_enabled(0x805);

        group_index = 0;
        sprite->tpage_abr = 0x60;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        actor->action_state_flags &= 0xDFFF;
        if (actor->action_count > 0) {
            white_rgb = 0xFFFFFF;
            group_cursor = (u8 *)actor;
            do {
                sprite_group = NODE_BODY(((ActorRecord *)group_cursor)->action_data.address);
                sprite_index = 0;
                if (sprite_group->entry_count > 0) {
                    do {
                        group_sprite = &sprite_group->entries[sprite_index];
                        group_sprite->color.word = white_rgb;
                        select_sprite_entry(group_sprite,(u8)(0x23), 0);
                        sprite_index++;
                    } while (sprite_index < sprite_group->entry_count);
                }
                group_cursor += 4;
                group_index++;
            } while (group_index < actor->action_count);
        }
        actor->action_phase++;
        break;
    }

    case ACTOR_DEFEAT_PLAY_OUT:
    {
        u8 *group_cursor;
        s32 fade_delta;

        group_index = 0;
        if (group_index < actor->action_count) {
            fade_delta = -0x101010;
            group_cursor = (u8 *)actor;
            do {
                sprite_group = NODE_BODY(((ActorRecord *)group_cursor)->action_data.address);
                sprite_index = 0;
                if (sprite_group->entry_count > 0) {
                    do {
                        sprite_group->entries[sprite_index].color.word += fade_delta;
                        sprite_index++;
                    } while (sprite_index < sprite_group->entry_count);
                }
                group_cursor += 4;
                group_index++;
            } while (group_index < actor->action_count);
        }
        if (sprite_group->entries[0].flags & SPRITE_ANIM_DONE) {
            sprite->frameTable = flame_frame_set_1;
            select_sprite_entry(sprite,(u8)(flame_frame_set_1[VIEW_DIRECTION(entity->facing)]),
                0);
            actor->action_timer = 0x80;
            actor->action_phase++;
        }
        break;
    }

    case ACTOR_DEFEAT_FADE_OUT:
    {
        u8 brightness;
        u8 tile_x;
        u8 tile_y;
        s32 effect_id;
        DungeonGlobalStatus *dungeon_state;

        entity->flags1C |= ACTOR_NO_STATUS_TINT;
        brightness = (u8)actor->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        actor->action_timer -= 0x10;
        if (sprite->color.c.r != 0) {
            break;
        }
        dungeon_state = &g_dungeon_status;
        if (dungeon_state->pending_display_owner == NODE_HEADER(entity)) {
            *(u32 *)&dungeon_state->pending_display_owner &= 0x7FFFFFFF;
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        effect_id = 0x3000;
        if (entity->flags1C & ACTOR_PLAYER_SIDE) {
            effect_id = 0x300;
        }
        update_map_cell_flags_with_item_limit((u8)(tile_x),(u8)(tile_y), effect_id);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    }
    }
}

/* Runs the shared hop and shrink update, then clears the record halfword at offset 0xB6. */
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
void wait_flame_status_and_animate(ActorRecord *in_actor, ObjectPosition *position, SpriteFrameState *in_sprite, ActorRecord *in_entity) {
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
        in_sprite->frameTable = flame_alt_direction_frames;
        select_sprite_entry(in_sprite,(u8)(flame_alt_direction_frames[VIEW_DIRECTION(in_entity->facing)]),
            0);
        in_actor->action_timer = 0;

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        in_actor->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(in_entity, STATUS_SLEEP) == 0) {
            in_sprite->frameTable = flame_alt_direction_frames;
            select_sprite_entry(in_sprite,(u8)(flame_alt_direction_frames[VIEW_DIRECTION(in_entity->facing)]),
                0);
            in_entity->flags1C |= ACTOR_HOVERING;
            if (!(in_sprite->flags & SPRITE_OFFSCREEN)) {

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                in_actor->action_phase++;
                return;
            }
            in_entity->flags1C &= ~0x200;
            in_actor->action_callback.handler = dispatch_flame_actions;
            return;
        }

        if (g_dungeon_status.flags & 0x1000) {
            return;
        }
        if (in_entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(in_actor, context, in_sprite, 0) != 0) {
                return;
            }
        }
        if (in_entity->mp == 0) {
            if (g_dungeon_status.flags & 0x2008) {
                return;
            }
            advance_actor_pending_action(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (has_pending_actor_or_turn_action(in_entity) != 0) {
            return;
        }
        entity_flags = in_entity->flags1C;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {

            begin_actor_move_to_target_facing(in_actor, context, in_sprite, in_entity);
            stat_value = in_actor->height_offset.parts.high;
            stat_delta = in_actor->tail.scratch.flame.bob_offset.halves.high;
            in_actor->tail.scratch.flame.bob_offset.halves.high = 0;
            in_actor->tail.scratch.flame.bob_frame = 0;
            in_actor->height_offset.parts.high = stat_value - stat_delta;
            update_flame_parent_motion(in_actor, context, in_sprite, in_entity);
            return;
        }
        if (in_entity->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(in_entity) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (check_entity_relation(in_entity,
                    NODE_BODY(owner->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(in_entity);
        on_actor_status_updated(in_entity);
        if ((s16)get_entity_effect_value(in_entity, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 tile = in_sprite->room_index;

            if (((tile == origin->room_index) && (tile >= 0)) ||
                ((s16)get_tile_chebyshev_distance(origin, in_sprite) < 2)) {
                if (!(generate_random_value() & 7)) {
                    clear_slots_of_type(in_entity, STATUS_SLEEP);
                }
            }
        }
        if ((s16)get_entity_effect_value(in_entity, STATUS_SLEEP) != 0) {
            return;
        }
        in_sprite->frameTable = flame_alt_direction_frames;
        select_sprite_entry(in_sprite,(u8)(flame_alt_direction_frames[VIEW_DIRECTION(in_entity->facing)]),
            0);

        updated_flags = in_entity->flags1C;
        updated_flags |= ACTOR_HOVERING;
        in_entity->flags1C = updated_flags;
        if (in_sprite->flags & SPRITE_OFFSCREEN) {
            in_entity->flags1C &= ~0x200;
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

        in_entity->flags1C &= ~0x200;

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
        direction_anims = flame_alt_direction_frames;
        anim->frameTable = direction_anims;
        select_sprite_entry(anim,
            direction_anims[VIEW_DIRECTION(actor->facing)],
            0);
        entity->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->mp != 0) {
            DungeonGlobalStatus *status_page;

            anim->frameTable = flame_frame_set_1;
            select_sprite_entry(anim,
                flame_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            actor->flags1C |= ACTOR_HOVERING;
            status_page = &g_dungeon_status;
            status_page->activity_counts.parts.pending_action_count++;
            entity->action_phase++;
            return;
        }

        scene_state_2 = &g_dungeon_status;
        if (scene_state_2->flags & 0x1000) {
            return;
        }

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(entity, position, anim, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, anim, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            u16 entity_value;
            u16 pending_delta;

            begin_actor_move_to_target_facing(entity, position, anim, actor);
            entity_value = entity->height_offset.parts.high;
            pending_delta = entity->tail.scratch.flame.bob_offset.halves.high;
            entity->tail.scratch.flame.bob_offset.halves.high = 0;
            entity->tail.scratch.flame.bob_frame = 0;
            entity->height_offset.parts.high = entity_value - pending_delta;
            update_flame_parent_motion(entity, position, anim, actor);
            return;
        }

        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }

        anim->frameTable = flame_frame_set_1;
        select_sprite_entry(anim,
            flame_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        actor->flags1C |= ACTOR_HOVERING;
        scene_state_2->activity_counts.parts.pending_action_count++;
        entity->action_phase++;
        return;
    case ACTOR_REST_END:
        if (anim->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *scene_state;

            scene_state = &g_dungeon_status;
            scene_state->activity_counts.parts.pending_action_count--;
            actor->flags1C &= ~0x208;
            entity->action_callback.handler = dispatch_flame_actions;
        }

        return;
    default:
        return;
    }
}

/*
 * Resumes the main actor handler after parent motion completes and the signed floor-trap check is
 * positive; during motion, restores movement frames when the alternate table is active and flags
 * 0x208 are clear.
 */
void update_flame_parent_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
 if(update_actor_transform_from_parent(body,motion,sprite,actor)!=0) {
  if(check_actor_floor_trap(sprite,actor)>0) body->action_callback.handler=dispatch_flame_actions;
 } else if(sprite->frameTable==flame_alt_direction_frames && !(actor->flags1C&(ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
  sprite->frameTable=flame_direction_frames;
  select_sprite_entry(sprite,flame_direction_frames[VIEW_DIRECTION(actor->facing)],0);
 }
}

/*
 * Runs update_thrown_actor_travel and installs dispatch_flame_actions only when it succeeds
 * and the signed floor-trap check returns positive.
 */
void finish_flame_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if ((s16)check_actor_floor_trap(sprite, actor) > 0) {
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

/* Runs update_spinning_actor_fall and installs dispatch_flame_actions when it returns nonzero. */
void finish_flame_spinning_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_spinning_actor_fall(body, motion, sprite, actor)) {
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
s32 project_flame_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused)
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
    GameWork *state_page;
    LinkedPointScratch *scratch;
    GpuContext *state;
    GpuContext *final_state;
    PointPacket *packet_end;
    PointPacket *next_packet;
    PointPacket *packet;
    DR_MODE *mode_packet;
    ObjectPosition *vertex;
    ObjectNodeHeader *previous;
    u32 depth_index;
    u16 vertex_x;

    vertex = position;
    state_page = &g_game_work;
    state = g_game_work.draw_buffer;
    scratch = (LinkedPointScratch *)0x1F800000;

    scratch->cursor = state->packetCursor;
    scratch->ot = &state->orderTag[GPU_ORDER_DEPTH_BASE];

    do {
        vertex_x = vertex->x.w.i;
        next_packet = scratch->cursor;
        packet = next_packet;
        scratch->x = vertex_x;
        scratch->y = vertex->y.w.i;
        scratch->z = vertex->z.w.i;
        scratch->cursor = next_packet + 1;

        depth_index = RotTransPers(scratch, &packet->data, &scratch->xy,
                             &scratch->depth);
        scratch->index = depth_index;

        if (depth_index < 0x1E0) {
            s32 shade_or_page;
            s32 pixel_mode;
            s32 blend_mode;
            s32 page_x;
            s32 tile_code;

            /* BYTES: Splitting the color word changes the subsequent per-channel scaling code. */
            *(u32 *)&packet->r = point->color;
            packet->r = packet->r * point->brightness / 256;

            packet->g = packet->g * point->brightness / 256;

            shade_or_page = packet->b * point->brightness;
            if (shade_or_page < 0) {
                shade_or_page += 0xFF;
                pixel_mode = 0;
            } else {
                pixel_mode = 0;
            }
            blend_mode = 1;
            packet->b = shade_or_page >> 8;
            setlen(packet, 2);
            tile_code = 0x6A;
            page_x = pixel_mode;
            packet->code = tile_code;

            addPrim(&scratch->ot[scratch->index], packet);

            mode_packet = (DR_MODE *)scratch->cursor;
            scratch->cursor = (PointPacket *)(mode_packet + 1);
            shade_or_page = GetTPage(pixel_mode, blend_mode, page_x, pixel_mode);
            SetDrawMode(mode_packet, 0, 0, (u16)shade_or_page, 0);

            addPrim(&scratch->ot[scratch->index], mode_packet);
        }

        previous = NODE_HEADER(point)->chain_next;
        point = NODE_BODY(previous);
        if (previous == 0) {
            break;
        }
        vertex = previous->position;
    } while (1);

    final_state = state_page->draw_buffer;
    packet_end = scratch->cursor;
    final_state->packetCursor = packet_end;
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
    lowered_z = position->z.v + (s32) 0xFFFE0000;
    position->z.v = lowered_z - (random_value & 0xFFF);
    object_data->brightness -= 8;
    if (((s16)object_data->brightness <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_HEADER(object_data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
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

    object_fields = allocate_list_node(0x211, &source_obj->next);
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
    R06_80174334_S_80174334_5 *packet;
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

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = 0x2000;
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
                             &packet->xy0.word, &packet->xy1.word,
                             &packet->xy2.word, &packet->xy3.word,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < 0x1E0) {
        if ((((u16)(packet->xy0.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy0.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy1.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy1.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy2.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy2.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy3.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy3.parts.y + 0x20) < 0x121))) {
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
                if (scratch->render_flags & 0x100) {
                    packet->unk_0E = sprite->clut;
                } else {
                    packet->unk_0E = sprite->clut +
                                              texture->clut;
                }
            } else {
                packet->unk_0E = texture->clut;
            }

            packet->unk_0C = scratch->uv_v_start +
                                      scratch->uv_u_start;
            packet->unk_18.u16 = scratch->uv_v_start +
                                       scratch->uv_u_extent;

            if (sprite->tpage_abr) {
                packet->unk_1A = sprite->tpage_abr +
                                           (texture->tpage & 0xFF9F);
            } else {
                packet->unk_1A = texture->tpage;
            }

            packet->unk_24.at00.v = scratch->uv_v_extent +
                                       scratch->uv_u_start;
            packet->unk_30.at00.v = scratch->uv_v_extent +
                                       scratch->uv_u_extent;

            if (packet->xy0.parts.x > packet->xy3.parts.x) {
                packet->unk_18.u8--;
                packet->unk_30.at00u.v--;
            }
            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                packet->unk_24.at01.v--;
                packet->unk_30.at01.v--;
            }

            packet->unk_04.at00.v = quad->colors[0].word;
            packet->unk_10 = quad->colors[1].word;
            packet->unk_1C = quad->colors[2].word;
            packet->unk_28 = quad->colors[3].word;

            SetPolyGT4(packet);

            tex_flags = texture->code;
            sprite->color.c.code = tex_flags;
            draw_flags = scratch->render_flags;
            if (draw_flags & 8) {
                sprite->color.c.code = (draw_flags & 4) ?
                    (tex_flags | 2) : (tex_flags & 0xFD);
            }

            packet->unk_04.at03.v |= sprite->color.c.code;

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
        project_and_queue_textured_quad(state, position, sprite,(s16)(0));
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
    if ((s16)piece->remaining_ticks <= 0) {
        NODE_HEADER(piece)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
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
                (s16)(-0x70 - (random_offset & 0x1F)));
        } else {
            particle_variant = rand() & 7;
            particle_strength = rand() & 0xFF;
            particle_strength |= 0x80;
            random_offset = rand();
            spawn_jittered_shaded_point(NODE_HEADER(effect), particle_variant, 0xF0, particle_strength,
                effect->vertices[0][0], effect->vertices[0][1],
                (s16)(-0x40 - (random_offset & 0x1F)));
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
        strip_obj = allocate_flagged_object_node(0x12);
        if (strip_obj != 0) {
            init_obj = strip_obj;
            callback = project_textured_quad_chain;
            strip_data = NODE_BODY(strip_obj);
            strip_data->remaining_ticks = 1;
            strip_data->unk_1C = 1;
            strip_obj->update_callback = tick_effect_lifetime;
            register_node(init_obj, callback);

            render_ctl = strip_obj->sprite;
            render_ctl->tpage_abr = 0x20;
            render_ctl->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            position = strip_obj->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v;

            render_ctl = strip_obj->sprite;
            render_ctl->scale_x = render_ctl->scale_y = 0x1000;
            render_ctl->color.c.r = render_ctl->color.c.g = render_ctl->color.c.b = 0x80;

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
            frame_data[8] = (u8)(frame_data[8] + effect->texture_offset * 4);
            frame_data = render_ctl->source;
            frame_data[9] = (u8)(frame_data[9] + ((effect->texture_tick & 3) * 8));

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
    if ((s16)effect->remaining_ticks <= 0) {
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

        entity = allocate_flagged_object_node(18);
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
        prim_flags |= 0xC;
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
        prim->color.c.r = 128;
        prim->scale_x = prim->scale_y = 4096;
        prim->color.c.g = base_level;
        prim->color.c.b = base_level;
        sub->red = prim->color.c.r;
        sub->green = prim->color.c.g;
        sub->blue = prim->color.c.b;
    }
}

/* Stops movement and waits for dungeon activity to finish, then clears the callback and counts the new
 * action. */
void wait_for_flame_action_slot(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = FLAME_STATE_REPLACEMENT;

    actor->movement_queue_state &= 0x7F;
    entity_data->action_callback.handler = wait_for_flame_action_slot;
    entity_data->action_id = kind;
    entity_data->action_phase = 0;
    actor->pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & 0x2000) && (has_pending_dungeon_activity(actor) == 0)) {
        entity_data->action_callback.handler = 0;
        entity_data->action_id = kind;
        entity_data->action_phase = 0;
        actor_action_reset_value = 0;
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
        colors->view.tint.parts.tint_r += (0x80 - colors->view.tint.parts.tint_r) / entity->ticks;
        colors->view.tint.parts.tint_g += (0x80 - colors->view.tint.parts.tint_g) / entity->ticks;
        colors->view.tint.parts.tint_b += (0x80 - colors->view.tint.parts.tint_b) / entity->ticks;

        entity->ticks--;
        if ((s16)entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void advance_flame_transition(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        actor->action_param = actor->facing;
        actor->flags1C &= ~ACTOR_HOVERING;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->facing);
        if (flame_image_load_done[0] == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing += 0x200;
            return;
        }

        run_cd_image_commands(flame_image_commands, flame_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(0x15, (void *)read_stream_cue_start_offset(), NULL);
        flame_effect_load_done[0] = 0;
        Control_CD(0xFF, resource_completion_callback_address, flame_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, 8, 0x300);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = flame_effect_load_done[0];
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        scene_color->view.tint.parts.tint_r +=
            (target_color->r - scene_color->view.tint.parts.tint_r) / body->action_timer;
        scene_color->view.tint.parts.tint_g +=
            (target_color->g - scene_color->view.tint.parts.tint_g) / body->action_timer;
        scene_color->view.tint.parts.tint_b +=
            (target_color->b - scene_color->view.tint.parts.tint_b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY:
    {
        s16 effect_index;
        ObjectPosition *effect_position;
        s32 position_z;

        node = allocate_flagged_object_node(0x12);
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
        effect_sprite->scale_x = effect_sprite->scale_y = 0x1000;
        effect_sprite->color.word = 0x808080;
        effect_index = lookup_masked_byte_table(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, dungeon_resource_buffer + flame_transition_effect_offsets[effect_index], 0);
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
            decrement_monster_entry_count(actor->species, 3);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, 0x300);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= 0x80000000;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, flame_transition_sprite_source[0], flame_sprite_vertex_y_offset[0], &staged_spawn_count) == 0) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, 0x300);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= 0x80000000;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->target = advance_staged_entity_load(sprite, actor);
        if (actor->target == NULL) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        actor->target->facing = actor->facing;
        model = actor->target;
        model_sprite = NODE_HEADER(model)->sprite;
        direction = VIEW_DIRECTION(model->facing);
        direction_frames = model_sprite->frameTable;
        select_indirect_table_entry(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->target->facing = actor->action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->pending_turn_updates = 0;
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
 * Runs propagate_actor_action_flag and installs dispatch_flame_actions when it returns
 * positive.
 */
void finish_flame_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (propagate_actor_action_flag(body, motion, sprite, actor) > 0) {
        body->action_callback.handler = dispatch_flame_actions;
    }
}
