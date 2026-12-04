#include "dungeon/effect/motion.h"
#include "shared/audio_commands.h"
#include "shared/sound_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/actor.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80083160.h"
#include "engine/graphics.h"
#include "dungeon/item/message.h"
#include "dungeon/item/state.h"
#include "dungeon/actor/state.h"
#include "slus.h"
#include "dungeon/system.h"

typedef struct S_800253C0_11 {
    u32 unk_00;
} S_800253C0_11;   /* amounts in advance_paired_object_sequence */

#include "dungeon/data.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/object.h"
#include "engine/scene.h"
#include "dungeon/item.h"


/* Advance the paired-object sequence, animating both objects and displaying the result. */
void advance_paired_object_sequence(ActorRecord *sequence, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *owner)
{
    void *message_id;
    GameWork *scene = &g_game_work;
    u8 *anim_entry;
    u8 state;
    u32 result_flags;
    void *object_slot;
    u8 brightness;
    s16 timer;
    s32 delta;
    GameWork *move_scene;
    s16 *table_x;
    s16 *table_y;

    state = sequence->action_phase;
    switch (state) {
        s32 coord_delta;
        s32 slot_value;
        u8 * page_cursor;
        ActorRecord *familiar;
        SpriteFrameState *child_sprite;
        void *message_text;
        s32 object_index_m;
        s32 old_x;
        ObjectPosition *child_position;
        s32 table_index_m;
    case 0:
        if (sequence->unk_AC.address == 0 || sequence->unk_B0.address == 0) {
            sequence->action_phase = 13;
            return;
        }
        {
            s32 sound_data = cd_cue_base;
            sound_set_cd_cue_parameters(0, sound_data, 0, 0x1000530);
        }
        {
            s32 cd_value = read_stream_cue_start_offset();
            Control_CD(21, cd_value, 0);
        }
        state = sequence->action_phase;
        sequence->action_phase = state + 1;
        return;

    case 1:
    {
        s32 index;
        GameWork *turn_scene;
        u16 old_angle;

        turn_scene = &g_game_work;
        old_angle = owner->facing;
        index = ((turn_scene->view.camera_rotation.parts.viewAngle +
            owner->facing + 0x100) >> 9) & 7;
        if (index == 2) {
            sprite->frameTable = player_facing_camera_direction_frames;
            anim_entry = player_facing_camera_direction_frames + ((((turn_scene->view.camera_rotation.parts.viewAngle +
                owner->facing) + 0x100) >> 9) & 7);
            set_sprite_animation_frame(sprite, *anim_entry, 0, 1);
            sequence->action_phase = sequence->action_phase + 1;
            return;
        }
        owner->facing = old_angle + 0x200;
        return;
    }

    case 2:
    {

        object_index_m = 0;
        slot_value = 0x20000000;
        message_text = sequence;

        do {
            familiar = (ActorRecord *)((ActorRecord *)message_text)->unk_AC.address;
            if ((familiar->flags14 & slot_value) != 0) {
                begin_actor_flagged_action(familiar, NODE_HEADER(familiar)->position,
                    NODE_HEADER(familiar)->sprite, (EntityRec *)familiar);
            }
            object_index_m++;
            message_text += 4;
        } while (object_index_m < 2);
    }
        state = sequence->action_phase;
        sequence->action_phase = state + 1;
        return;

    case 3:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        {

            u32 mask;
            void *child_slot;
            object_index_m = 0;
            mask = 0x100000;
            child_slot = sequence;
            do {
                u16 angle;
                familiar = (ActorRecord *)((ActorRecord *)child_slot)->unk_AC.address;
                child_slot = (u8 *)child_slot + 4;
                object_index_m++;
                familiar->flags14 |= mask;
                angle = familiar->facing;
                familiar->unk_8A = angle;
            } while (object_index_m < 2);
        }

        sequence->action_phase++;
        sequence->action_timer = 32;
case 4:
        brightness = scene->view.tint.parts.tint_r;
        timer = sequence->action_timer;
        delta = (32 - brightness) / timer;
        brightness = brightness + delta;
        message_text = &scene->view.tint.parts.tint_r;
        object_index_m = 0;
        object_slot = sequence;
        move_scene = &g_game_work;
        table_x = dir_step_x;
        table_y = dir_step_y;
        scene->view.tint.parts.tint_r = brightness;
        ((u8 *)message_text)[1] = brightness;
        ((u8 *)message_text)[2] = brightness;
        do {
            s32 step_delta;
            s32 frames_left;
            s32 coord;
            s32 coord_y;
            s32 previous_x;
            s32 old_y;

            table_index_m = (object_index_m << 11) - move_scene->view.camera_rotation.parts.viewAngle;
            familiar = (ActorRecord *)((ActorRecord *)object_slot)->unk_AC.address;
            table_index_m += 0x100;
            table_index_m >>= 8;
            table_index_m &= 0xE;
            coord = (s32)sprite->tile_x + table_x[table_index_m >> 1];
            frames_left = sequence->action_timer;
            coord = coord << 6;
            child_position = NODE_HEADER(familiar)->position;
            previous_x = child_position->x.w.i - 0x20;
            coord = coord - previous_x;
            child_position->x.w.i = child_position->x.w.i + coord / frames_left;
            coord_y = (s32)sprite->tile_y;
            {
                coord_y = coord_y + table_y[table_index_m >> 1];
            }
            coord_y = coord_y << 6;
            old_y = child_position->y.w.i - 0x20;
            coord_y = coord_y - old_y;
            child_position->y.w.i = child_position->y.w.i +
                coord_y / sequence->action_timer;
            {
                s32 old_z = child_position->z.w.i;
                s32 z_delta = position->z.w.i - old_z;
                child_position->z.w.i = child_position->z.w.i +
                    z_delta / sequence->action_timer;
            }

            {
                s32 angle = move_scene->view.camera_rotation.parts.viewAngle + familiar->facing;
                u16 old_angle = familiar->facing;
                if ((((angle + 0x100) >> 9) & 7) != 2) {
                    familiar->facing = old_angle + 0x200;
                }
            }
            object_index_m++;
            object_slot = (u8 *)object_slot + 4;
        } while (object_index_m < 2);
        timer = sequence->action_timer - 1;
        sequence->action_timer = timer;
        if (timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        {
            GameWork *snap_scene;
            s16 *snap_x;
            s16 *snap_y;
            void *final_slot;
            ((S_800253C0_11 *)(u8 *)message_text)->unk_00 = 0x2C202020;
            object_index_m = 0;
            snap_scene = &g_game_work;
            snap_x = dir_step_x;
            snap_y = dir_step_y;
            final_slot = sequence;
            do {
                s32 table_index = (object_index_m << 11) - snap_scene->view.camera_rotation.parts.viewAngle;
                s32 x;
                s32 y;
                table_index += 0x100;
                table_index >>= 8;
                familiar = (ActorRecord *)((ActorRecord *)final_slot)->unk_AC.address;
                table_index &= 0xE;
                x = (s32)sprite->tile_x + snap_x[table_index >> 1];
                child_position = NODE_HEADER(familiar)->position;
                child_position->x.w.i = (x << 6) + 0x20;
                y = (s32)sprite->tile_y + snap_y[table_index >> 1];
                child_position->y.w.i = (y << 6) + 0x20;
                child_position->z.w.i = position->z.w.i;
                final_slot = (u8 *)final_slot + 4;
                object_index_m++;
            } while (object_index_m < 2);
            {
                coord_delta = 16;
                state = sequence->action_phase;
                sequence->action_timer = coord_delta;
            }
        }
        sequence->action_phase = state + 1;
        return;

    case 5:
    {
        s16 ticks = sequence->action_timer - 1;
        sequence->action_timer = ticks;
        if (ticks > 0) {
            return;
        }
        create_six_trailing_effects(position->x.w.i, position->y.w.i,
            position->z.w.i, sprite);
        {
            coord_delta = 32;
            state = sequence->action_phase;
            sequence->action_timer = coord_delta;
        }
        sequence->action_phase = state + 1;
        return;
    }

    case 6:
    {
        s16 ticks = sequence->action_timer - 1;

        sequence->action_timer = ticks;
        if (ticks > 0) {
            return;
        }
        object_index_m = 0;
        page_cursor = (u8 *)sequence;
        do {
            familiar = (ActorRecord *)((ActorRecord *)(void *)page_cursor)->unk_AC.address;
            create_six_trailing_effects_for_target(position, NODE_HEADER(familiar)->position, familiar, sprite);
            page_cursor += 4;
            object_index_m++;
        } while (object_index_m < 2);
        {
            GpuRectBuffer texture_rect;
            sequence->action_phase++;
            sequence->action_timer = 60;
            texture_rect.halves[0] = 0x340;
            texture_rect.halves[1] = 0x180;
            texture_rect.halves[3] = 0x40;
            texture_rect.halves[2] = 0x40;
            draw_textured_ellipse(paired_sequence_ellipse_parameters, &texture_rect.rect, 1, 0);
        }
        return;
    }

    case 7:
        draw_paired_clipped_sprites(sequence->unk_AC.address, sequence->unk_B0.address);
        {
            s16 ticks = sequence->action_timer - 1;
            sequence->action_timer = ticks;
            if (ticks > 0) {
                return;
            }
            {
                coord_delta = 8;
                state = sequence->action_phase;
                sequence->action_timer = coord_delta;
            }
            sequence->action_phase = state + 1;
            return;
        }

    case 8:
        draw_paired_clipped_sprites(sequence->unk_AC.address, sequence->unk_B0.address);
        {
            s16 ticks = sequence->action_timer - 1;
            sequence->action_timer = ticks;
            if (ticks > 0) {
                return;
            }
        }
        if (has_enough_available_nodes(13) == 0) {
            return;
        }
        {
            GameWork *work = &g_game_work;
            long step_x = (long)dir_step_x;
            long step_y = (long)dir_step_y;
            message_id = get_unused_text_buffer();
            message_text = write_text_byte_and_advance(8, message_id);
            message_text = append_entity_display_text(sequence->unk_AC.address, message_text);
            message_text = expand_text_control_codes(paired_sequence_link_text, message_text);
            message_text = append_entity_display_text(sequence->unk_B0.address, message_text);
            message_text = expand_text_control_codes(fusion_period, message_text);
            {
                familiar =
                    (ActorRecord *)select_object_by_flags_and_keys(sequence->unk_AC.address,
                    sequence->unk_B0.address,
                    &result_flags);
                owner->target = familiar;
                if (familiar != 0) {
                    ActorRecord *other;
                    ActorRecord *child_slot;
                    object_index_m = 0;
                    do {
                        child_slot = (ActorRecord *)((u8 *)sequence + object_index_m * sizeof(void *));
                        slot_value = (s16)object_index_m;
                        other = (ActorRecord *)child_slot->unk_AC.address;
                        create_linked_graphic_chain(NODE_HEADER(other)->position, other,
                            slot_value, familiar == other);
                        if (familiar == child_slot->unk_AC.address) {
                            s32 angle;
                            s32 index;
                            s32 x;
                            s32 y;
                            angle = work->view.camera_rotation.parts.viewAngle;
                            angle = -angle;
                            index = ((angle + 0x500) >> 8) & 0xE;
                            x = sprite->tile_x + *(s16 *)(index + step_x);
                            y = sprite->tile_y + *(s16 *)(index + step_y);
                            create_positioned_graphic_object((s16)((x << 6) + 0x20),
                                (s16)((y << 6) + 0x20),
                                owner->ground_height, slot_value, familiar);
                        }
                        object_index_m++;
                    } while (object_index_m < 2);
                    {

                        register s32 sprite_x;
                        register s32 sprite_flags;
                        void *final_slot;
                        object_index_m = 0;
                        sprite_x = 32;
                        sprite_flags = 12;
                        final_slot = sequence;
                        do {

                            u16 child_y;
                            familiar = (ActorRecord *)((ActorRecord *)final_slot)->unk_AC.address;
                            child_sprite = NODE_HEADER(familiar)->sprite;
                            child_y = child_sprite->clut;
                            child_sprite->tpage_abr = sprite_x;
                            child_sprite->flags = sprite_flags;
                            child_sprite->clut = child_y - 128;
                            final_slot = (u8 *)final_slot + 4;
                            object_index_m++;
                        } while (object_index_m < 2);
                    }
                    sequence->action_timer = 38;
                    sequence->action_phase++;
                } else {
                    message_text = write_text_byte_and_advance(10, message_text);
                    message_text = expand_text_control_codes(paired_sequence_second_line_text, message_text);
                    sequence->action_timer = 32;
                    sequence->action_phase += 2;
                }
            }
            clear_byte_and_advance(message_text);
            display_text_with_fullwidth_adjustment(message_id);
            return;
        }

    case 9:
        draw_paired_clipped_sprites(sequence->unk_AC.address, sequence->unk_B0.address);
        {
            void *child_slot = sequence;
            object_index_m = 0;
            do {

                u32 red;
                u32 green;
                u32 blue;
                familiar = (ActorRecord *)((ActorRecord *)child_slot)->unk_AC.address;
                child_sprite = NODE_HEADER(familiar)->sprite;
                red = child_sprite->color.c.r;
                green = child_sprite->color.c.g;
                child_sprite->color.c.r = red - (red >> 1);
                child_sprite->color.c.g = green - (green >> 1);
                blue = child_sprite->color.c.b;
                child_sprite->color.c.b = blue - (blue >> 1);
                if (child_sprite->color.c.r < 5) {
                    child_sprite->color.c.b = 0;
                    child_sprite->color.c.g = 0;
                    child_sprite->color.c.r = 0;
                }
                object_index_m++;
                child_slot = (u8 *)child_slot + 4;
            } while (object_index_m < 2);
            {
                s16 ticks = sequence->action_timer - 1;
                sequence->action_timer = ticks;
                if (ticks > 0) {
                    return;
                }
            }
        }
        {
            familiar = owner->target;
            if (familiar != 0) {
                void **first_slot;
                void **text_slot;
                void **removed_slot;

                message_id = get_unused_text_buffer();
                first_slot = &sequence->unk_AC.address;
                text_slot = first_slot;
                if (*first_slot != familiar) {
                    text_slot = &sequence->unk_B0.address;
                }
                message_text = message_id;
                message_text = append_entity_display_text(*text_slot, message_text);
                message_text = expand_text_control_codes(paired_sequence_target_suffix_text, message_text);
                text_slot = first_slot;
                if (*first_slot == familiar) {
                    text_slot = &sequence->unk_B0.address;
                }
                message_text = append_entity_display_text(*text_slot, message_text);
                message_text = expand_text_control_codes(fusion_period, message_text);
                message_text = write_status_prefix_bytes(message_text);
                message_text = clear_byte_and_advance(message_text);
                message_text = write_text_byte_and_advance(17, message_text);
                display_text_with_fullwidth_adjustment(message_id);
                familiar = (ActorRecord *)merge_creature_abilities_and_state(sequence->unk_AC.address,
                    sequence->unk_B0.address, 0);
                removed_slot = first_slot;
                if (*first_slot == familiar) {
                    removed_slot = &sequence->unk_B0.address;
                }
                *removed_slot = 0;
                message_id = get_unused_text_buffer();
                message_text = build_status_effect_name_list(familiar, message_id);
                message_text = clear_byte_and_advance(message_text);
                display_text_with_fullwidth_adjustment(message_id);
            }
        }
        {
            GameWork *restore_scene;
            s16 *row_x;
            object_index_m = 0;
            restore_scene = &g_game_work;
            row_x = dir_step_x;
loop_7:
            {
                familiar =
                    (ActorRecord *)*(void **)((unsigned long)&sequence->unk_AC.address + object_index_m * sizeof(void *));
                if (familiar != 0) {
                    s32 index;
                    s32 effect_size;
                    s32 x;
                    s32 y;
                    s32 z;
                    child_position = NODE_HEADER(familiar)->position;
                    child_sprite = NODE_HEADER(familiar)->sprite;
                    child_sprite->color.word = 0x808080;
                    child_sprite->tpage_abr = 0;
                    child_sprite->clut &= 0x3F;
                    child_sprite->flags &= 0xFFF3;
                    index = (((-restore_scene->view.camera_rotation.parts.viewAngle + 0x500) >> 8) & 0xE);
                    x = sprite->tile_x + row_x[index >> 1];
                    child_position->x.w.i = (x << 6) + 0x20;
                    effect_size = 16;
                    y = sprite->tile_y + dir_step_y[index / 2];
                    child_position->y.w.i = (y << 6) + 0x20;
                    z = (u16)position->z.w.i;
                    child_position->z.w.i = z;
                    create_four_groups_of_angular_effects(child_position->x.w.i, child_position->y.w.i,
                        (s16)(z - 0x20), effect_size);
                }
                object_index_m++;
            }
            if (object_index_m < 2)
                goto loop_7;
            {
                coord_delta = 64;
                state = sequence->action_phase;
                sequence->action_timer = coord_delta;
            }
            sequence->action_phase = state + 1;
            return;
        }

    case 10:
    {
        s16 ticks = sequence->action_timer - 1;
        sequence->action_timer = ticks;
        if (ticks > 0) {
            return;
        }
        {
            coord_delta = 32;
            state = sequence->action_phase;
            sequence->action_timer = coord_delta;
        }
        sequence->action_phase = state + 1;
        return;
    }

    case 11:
    {
        void *child_slot;
        s32 target_level;
        register void *final_slot;
        s16 ticks;
        s32 step;
        s32 shade;
        s32 old_coord;
        s32 step_delta;
        s32 x;
        s32 current_angle;
        u16 old_angle;
        u32 saved_angle;
        register u32 clear_flags;

        step = (128 - scene->view.tint.parts.tint_r) / sequence->action_timer;
        page_cursor = (&scene->view.tint.parts.tint_r);
        object_index_m = 0;
        child_slot = sequence;
        shade = scene->view.tint.parts.tint_r + step;
        scene->view.tint.parts.tint_r = shade;
        (page_cursor)[2] = shade;
        (page_cursor)[1] = shade;
        do {
            familiar = (ActorRecord *)((ActorRecord *)child_slot)->unk_AC.address;
            if (familiar != 0) {
                child_sprite = NODE_HEADER(familiar)->sprite;
                child_position = NODE_HEADER(familiar)->position;
                {
                    s32 coord;
                    coord = (s32)child_sprite->tile_x;
                    coord = coord << 6;
                    old_x = child_position->x.w.i - 0x20;
                    coord = coord - old_x;
                    child_position->x.w.i = child_position->x.w.i +
                        coord / sequence->action_timer;
                }
                {
                    s32 y;
                    s32 old_y;
                    y = (s32)child_sprite->tile_y;
                    y = y << 6;
                    old_y = child_position->y.w.i - 0x20;
                    y = y - old_y;
                    child_position->y.w.i = child_position->y.w.i +
                        y / sequence->action_timer;
                }
                {
                    s32 old_z = child_position->z.w.i;
                    s32 z_delta = familiar->ground_height - old_z;
                    child_position->z.w.i = child_position->z.w.i +
                        z_delta / sequence->action_timer;
                }
                saved_angle = (u16)familiar->unk_8A;
                familiar->facing =
                    familiar->facing & 0xFFF;
                saved_angle = saved_angle & 0xFFF;
                familiar->unk_8A = saved_angle;
                current_angle = familiar->facing;
                old_angle = familiar->facing;
                if (current_angle != (s16)saved_angle) {
                    familiar->facing = old_angle + 0x200;
                }
            }
            object_index_m++;
            child_slot = (u8 *)child_slot + 4;
        } while (object_index_m < 2);
        ticks = sequence->action_timer - 1;
        sequence->action_timer = ticks;
        if (ticks > 0) {
            return;
        }
        ((S_800253C0_11 *)page_cursor)->unk_00 = 0x2C808080;
        object_index_m = 0;
        clear_flags = 0xFFEFFFFF;
        final_slot = sequence;
        do {
            familiar = (ActorRecord *)((ActorRecord *)final_slot)->unk_AC.address;
            if (familiar != 0) {
                child_sprite = NODE_HEADER(familiar)->sprite;
                x = child_sprite->tile_x;
                child_position = NODE_HEADER(familiar)->position;
                child_position->x.w.i = (x << 6) + 0x20;
                child_position->y.w.i = ((s32)child_sprite->tile_y << 6) + 0x20;
                child_position->z.w.i = familiar->ground_height;
                familiar->flags14 &= clear_flags;
            }
            object_index_m++;
            final_slot = (u8 *)final_slot + 4;
        } while (object_index_m < 2);
        state = sequence->action_phase;
        sequence->action_phase = state + 1;
        return;
    }

    case 12:
        sprite->frameTable = player_facing_camera_end_direction_frames;
        anim_entry = player_facing_camera_end_direction_frames + ((((g_game_work.view.camera_rotation.parts.viewAngle +
            owner->facing) + 0x100) >> 9) & 7);
        set_sprite_animation_frame(sprite, *anim_entry, 0, 1);
        state = sequence->action_phase;
        sequence->action_phase = state + 1;
        return;

    case 13:
        if ((sprite->flags & 0xE000) == 0) {
            return;
        }
        {
            u16 value;
            value = g_dungeon_status.flags;
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.flags = value | 0x812;
        }
        sequence->unk_8C.address =handle_player_input;

    }
    return;
}
