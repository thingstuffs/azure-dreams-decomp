#include "shared/object_node_flags.h"
#include "shared/game_state.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_links.h"
#include "shared/gpu_packets.h"
/* Direction-selection menu animation, preview objects, and terrain rendering. */

enum SelectionMenuState {
    SELECTION_MENU_INIT = 0,
    SELECTION_MENU_OPEN = 1,
    SELECTION_MENU_INPUT = 2,
    SELECTION_MENU_WAIT_CHILDREN = 3,
    SELECTION_MENU_CLOSE = 4,
};

enum PreviewFadeState {
    PREVIEW_FADE_INIT = 0,
    PREVIEW_FADE_IN = 1,
    PREVIEW_FADE_HOLD = 2,
    PREVIEW_FADE_OUT = 3,
};

enum SelectionShadeState {
    SELECTION_SHADE_INIT = 0,
    SELECTION_SHADE_IN = 1,
    SELECTION_SHADE_OUT_INIT = 3,
    SELECTION_SHADE_OUT = 4,
};
#include "dungeon/level.h"
#include "dungeon/menu.h"
#include "dungeon/menu/select.h"
#include "dungeon/item.h"
#include "slus/animation_tick_data.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/motion.h"
#include "engine/graphics.h"
/* Eases the selection sprite toward the selected entry, advances its animation, and toggles visibility
   while blinking. */
void follow_selection_and_blink_sprite(void *motion_state, ObjectPosition *position, SpriteFrameState *draw_state) {
    s16 move_ticks;
    s32 target_y;
    s16 ticks_left;
    S_81809800_4 *target_pos;
    S_81809800_3 *target_node;
    void *owner;
    s32 current_y;
    s32 node_index;
    s16 *update_counts;
    s16 blink_ticks;
    u16 blink_remaining;

    owner = (*(void **)((u8 *)motion_state + 0));
    node_index = ((S_81809800_0 *)owner)->unk_26;
    update_counts = selection_animation_counters;
    target_node = ((S_81809800_1 *)(((node_index * 4) + owner)))->unk_0C;
    current_y = position->x.w.i;
    target_pos = target_node->unk_08;
    target_y = target_pos->unk_00.w.i;
    update_counts[0] = (s16) ((u16) update_counts[0] + 1);
    if ((target_y != current_y) || (target_pos->unk_04.w.i
        != position->y.w.i)) {
        ((EntityRec *)motion_state)->z.w.i = 2;
    }
    move_ticks = ((EntityRec *)motion_state)->z.w.i;
    if (move_ticks != 0) {
        position->x.v = (s32) (position->x.v
            + ((s32) (target_pos->unk_00.v
            - position->x.v) / move_ticks));
        position->y.v = (s32) (position->y.v
            + ((s32) (target_pos->unk_04.v
            - position->y.v) / (s16) ((EntityRec *)motion_state)->z.w.i));
        ticks_left = (u16) ((EntityRec *)motion_state)->z.w.i - 1;
        ((EntityRec *)motion_state)->z.w.i = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            position->x.w.i = (s16) (u16) target_pos->unk_00.w.i;
            position->y.w.i = (s16) (u16) target_pos->unk_04.w.i;
            ((EntityRec *)motion_state)->z.w.i = 0;
        }
    }
    advance_sprite_animation_and_textures(draw_state, target_y, target_pos, position);
    blink_ticks = (*selection_blink_timer);
    blink_remaining = *(u16 *)&(*selection_blink_timer);
    if (blink_ticks != 0) {
        *(u16 *)&(*selection_blink_timer) = (u16) (blink_remaining - 1);
    }
    if ((*(u16 *)&(*selection_blink_timer)) & 1) {
        draw_state->flags = (u16) (draw_state->flags | 0x80);
    } else {
        draw_state->flags = (u16) (draw_state->flags & 0xFF7F);
    }
}

/* Creates the menu selection sprite with its image, normal scale, owner data, and movement and
   blinking callback. */
void *create_selection_blink_sprite(s32 user_data) {
    SpriteFrameState *sprite;
    S_80025170_0 *object;

    object = allocate_flagged_object_node(0x12);
    if (object != NULL) {
        sprite = object->unk_0C;
        object->unk_10 = (void *)follow_selection_and_blink_sprite;
        select_record_entry_and_value(sprite, &menu_effect_sprite_entries, 0);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.word = 0x2C808080;
        sprite->tpage_abr = 0x20;
        sprite->flags = (u16) (sprite->flags | 0xC);
        object->unk_20 = user_data;
    }
    return object;
}

/* Animates the direction-selection menu, handles familiar direction changes, and retires its child
   objects. */
void update_selection_menu_animation(void *menu_in, void *motion_in, SpriteFrameState *appearance_in) {
    s32 *side_ptr;
    u16 target_y;
    u16 entry_counter;
    void *side_data;
    s16 exit_ticks;
    s16 selected_side;
    s16 turn_ticks;
    s16 enter_left;
    s16 turn_left;
    s32 exit_left;
    s32 state;
    s32 step_index;
    s16 wrap_side;
    s32 x_in_bounds;
    u16 *other_dir_dst;
    u16 *other_dir_src;
    u16 *wrapped_dir_src;
    u16 *other_dir;
    u16 *next_dir_dst;
    u16 scale_y;
    u16 scale_z;
    u16 enter_tilt;
    u16 exit_tilt;
    u32 target_x;
    u32 input_angle;
    u8 exit_shade;
    u8 faded_shade;
    u8 enter_shade;
    u8 lit_shade;
    void **other_slot;
    void **other_slot_data;
    void **first_slot;
    S_8002520C_1 *motion;
    S_8002520C_14 *actor;
    void *side_object;
    s32 side_count;
    void *side_cursor;
    GameWork *state_base;
    SpriteFrameState *appearance;
    u8 *direction_page;
    s32 *world_page;
    S_8002520C_0 *menu = menu_in;
    void *motion_data = motion_in;

    entry_counter = selection_animation_counters[0];
    selection_animation_counters[0] = entry_counter + 1;
    motion = motion_data;
    appearance = appearance_in;
    state_base = &g_game_work;
    state = menu->unk_1C;
    switch ((u32)state) {
    case SELECTION_MENU_INIT:
        register_node(NODE_HEADER(menu), &render_three_by_three_terrain_grid);
        motion->unk_02 = -0x180;
        motion->unk_06 = -0x20;
        appearance->angle_x = 0x1000U;
        appearance->scale_y = 0x1000U;
        appearance->scale_x = 0x1000U;
        menu->unk_22 = 8;
        menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
                    /* fallthrough */
    case SELECTION_MENU_OPEN:
        side_data = (void *)(menu->unk_22);
        if (((s16)side_data) != 0) {
            motion->unk_02 = (s16) ((u16) motion->unk_02 + ((s32) (-0x80 - motion->unk_02) / ((s16)side_data)));
            motion->unk_0A = rsin(menu->unk_22 << 5) + 0x400;
            enter_tilt = appearance->angle_x;
            appearance->angle_x = (u16) (enter_tilt + ((s32) (0xD00
                - enter_tilt) / (s16) menu->unk_22));
            enter_shade = appearance->color.c.b;
            lit_shade = enter_shade + ((s32) (0x80 - enter_shade) / (s16) menu->unk_22);
            appearance->color.c.b = lit_shade;
            appearance->color.c.g = lit_shade;
            appearance->color.c.r = lit_shade;
        }
        enter_left = (u16) menu->unk_22 - 1;
        menu->unk_22 = enter_left;
        if ((enter_left << 0x10) <= 0) {
            motion->unk_02 = -0x80;
            motion->unk_06 = -0x20;
            motion->unk_0A = 0x400;
            appearance->angle_x = 0xD00U;
            appearance->color.c.b = 0x80U;
            appearance->color.c.g = 0x80U;
            appearance->color.c.r = 0x80U;
            menu->unk_22 = 0;
            menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
            case SELECTION_MENU_INPUT:
        }
        if (selection_blink_timer[0] == 0) {
            S_8002520C_6 *cell;
            input_angle = resolve_player_input_facing(((u16) appearance->angle_z >> 9) & 7,
                &dungeon_actor_ring_anchor->unk_A0.parts.high, 0) & 0xFFFF;
            if ((input_angle != 0xFFF) && ((state_base->pressed_buttons) & 0xF000)) {
                s32 step_or_cell;
                s32 side_index;
                u16 *x_step_ptr;
                s16 *y_step_ptr;
                u32 base_x;
                u16 x_value;
                u32 y_value;
                s32 compare_x;

                {

                    input_angle = input_angle >> 9;
                    side_index = menu->unk_26;
                    step_index = input_angle & 7;
                }
                step_or_cell = step_index * 2;
                side_object = menu->side_slots[side_index];
                side_data = side_object + 0x20;
                cell = ((S_8002520C_5_pre *)side_data)[-1].unk_00;
                {
                    s32 step_value;
                    s32 cell_coord;

                    x_step_ptr = (u16 *) (step_or_cell + ((s32)((s32) ((u16 *)dir_step_x))));
                    step_value = *x_step_ptr;
                    cell_coord = cell->unk_24;
                    base_x = cell_coord + step_value;
                    y_step_ptr = &dir_step_y[step_index];
                    cell_coord = cell->unk_25;
                    step_value = (u16)*y_step_ptr;
                    y_value = cell_coord + step_value;
                }
                target_y = (u16) y_value;

                x_value = base_x;
                compare_x = x_value & 0xFFFF;
                if (compare_x == 1) {
                    if ((y_value & 0xFFFF) == compare_x) {
                        s32 next_y;
                        s32 x_step;

                        x_step = *x_step_ptr;
                        next_y = (u16)*y_step_ptr;
                        x_value = x_step + base_x;
                        target_y = (u16)(y_value + next_y);
                    }
                    first_slot = &menu->side_slots[0];
                } else {
                    first_slot = &menu->side_slots[0];
                }
                step_or_cell = menu->unk_26;
                other_slot = first_slot;
                if (step_or_cell == 0) {
                    other_slot = &menu->side_slots[1];
                }
                if (*other_slot != NULL) {
                    other_slot_data = first_slot;
                    if (step_or_cell == 0) {
                        other_slot_data = &menu->side_slots[1];
                    }
                    step_or_cell = (s32) ((S_8002520C_7 *)(*other_slot_data))->unk_0C;
                    state = ((S_8002520C_8 *)((void *) step_or_cell))->unk_24;
                    target_x = x_value & 0xFFFF;
                    if (target_x != state) {
                        x_in_bounds = target_x < 3U;
                    } else {
                        y_value = target_y;
                        if (y_value == ((S_8002520C_8 *)((void *) step_or_cell))->unk_25) {
                            s32 y_step_value;

                            step_or_cell = step_index & 0xFFFF;
                            x_value += dir_step_x[step_or_cell];
                            y_step_value = y_value + (u16)dir_step_y[step_or_cell];
                            target_y = y_step_value;
                        }
                        x_in_bounds = (x_value & 0xFFFF) < 3U;
                    }
                } else {
                    x_in_bounds = (x_value & 0xFFFF) < 3U;
                }
                if ((x_in_bounds != 0) && (target_y < 3U)) {
                    ((S_8002520C_5 *)side_data)->unk_96 = 8;
                    cell->unk_24 = (u8) x_value;
                    cell->unk_25 = (u8) target_y;
                }
            }
            if ((state_base->pressed_buttons) & 0x40) {
                s16 direction;

                play_sound_if_enabled(0x503);
                {
                    s32 side_offset;
                    S_8002520C_10 *world_node;

                    world_page = (s32 *)0x800E0000;
                    side_offset = menu->unk_26;
                    side_ptr = (s32 *)(((S_8002520C_9 *)world_page)->unk_3D7C);
                    side_offset *= 4;
                    world_node = (void *) (side_offset + (long)menu);
                    world_node = world_node->unk_0C;
                    side_offset += (s32)side_ptr;
                    cell = (world_node->unk_0C);
                    actor = ((S_8002520C_11 *)((void *) side_offset))->unk_AC;
                    direction = ((u32)get_rounded_facing_and_rounding_flag(1, 1, cell->unk_24, cell->unk_25,
                        &target_y) >> 9) & 7;
                }
                {
                    s32 turned_dir;
                    S_8002520C_13 *direction_entry;

                    turned_dir = direction - 2;
                    step_index = menu->unk_26;
                    direction_page = (u8 *)0x80010000;
                    direction_entry = (S_8002520C_13 *)(((s16)step_index * 2) + direction_page);
                    if ((turned_dir & 7) != direction_entry->unk_2094) {
                        direction = (direction - 2) & 7;
                        direction_entry->unk_2094 = direction;
                        actor->unk_45 = (s8) direction;
                        append_packed_action_record(((S_8002520C_9 *)world_page)->unk_3D7C, 0x90, menu->unk_26,
                            direction);
                        selected_side = menu->unk_26;
                        other_dir = &GAME_STATE->familiar_direction[0];
                        if (selected_side == 0) {
                            other_dir = &GAME_STATE->familiar_direction[1];
                        }
                        if (*other_dir == ((S_8002520C_23 *)(((selected_side * 2) + direction_page)))->unk_2094) {
                            next_dir_dst = &GAME_STATE->familiar_direction[0];
                            if (selected_side == 0) {
                                next_dir_dst = &GAME_STATE->familiar_direction[1];
                            }
                            other_dir_src = &GAME_STATE->familiar_direction[0];
                            if (selected_side == 0) {
                                other_dir_src = &GAME_STATE->familiar_direction[1];
                            }
                            *next_dir_dst = *other_dir_src + 1;
                            wrap_side = menu->unk_26;
                            other_dir_dst = &GAME_STATE->familiar_direction[0];
                            if (wrap_side == 0) {
                                other_dir_dst = &GAME_STATE->familiar_direction[1];
                            }
                            wrapped_dir_src = &GAME_STATE->familiar_direction[0];
                            if (wrap_side == 0) {
                                wrapped_dir_src = &GAME_STATE->familiar_direction[1];
                            }
                            *other_dir_dst = *wrapped_dir_src & 7;
                        }
                    }
                }
                if (last_frame_ticks != 0) {
                    selection_blink_target[0] = (u16) menu->unk_26;
                    selection_blink_timer[0] = (s16) (0x20 / (s32) last_frame_ticks);
                }
                ((S_8002520C_25 *)(((S_8002520C_24 *)(((menu->unk_26 * 4)
                    + (u8 *)menu)))->unk_0C))->unk_B6 = 1;
            }
            if ((state_base->pressed_buttons) & 8) {
                menu->unk_20 = (u16) (menu->unk_20 - 0x200);
            }
            if ((state_base->pressed_buttons) & 4) {
                menu->unk_20 = (u16) (menu->unk_20 + 0x200);
            }
        }
        if (menu->unk_1E != (s16) menu->unk_20) {
            menu->unk_1E = (s16) menu->unk_20;
            menu->unk_24 = 8;
        }
        turn_ticks = menu->unk_24;
        if (turn_ticks != 0) {
            appearance->angle_z = (u16) (appearance->angle_z + ((s32) (menu->unk_1E
                - (s16) appearance->angle_z) / turn_ticks));
            turn_left = (u16) menu->unk_24 - 1;
            menu->unk_24 = turn_left;
            if ((turn_left << 0x10) <= 0) {
                appearance->angle_z = (u16) menu->unk_1E;
                menu->unk_24 = 0;
                appearance->angle_z = (u16) (appearance->angle_z & 0xFFF);
                menu->unk_1E = (s16) ((u16) menu->unk_1E & 0xFFF);
                menu->unk_20 = (u16) (menu->unk_20 & 0xFFF);
                return;
            }
        }
        break;
    case SELECTION_MENU_WAIT_CHILDREN:
        for (side_count = 0, side_cursor = menu; (s32) side_count < 2; side_count++, side_cursor += 4) {
            side_object = ((S_8002520C_15 *)side_cursor)->unk_0C;
            if ((side_object != NULL) && (((S_8002520C_16 *)side_object)->unk_B6 != 0)) {
                return;
            }
        }
        menu->unk_22 = 8;
        motion->unk_16 = 8U;
        menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
        /* fallthrough */
    case SELECTION_MENU_CLOSE:
                exit_ticks = menu->unk_22;
                if (exit_ticks != 0) {
                    motion->unk_02 = (s16) ((u16) motion->unk_02 + ((s32) (-0x480 - motion->unk_02) / exit_ticks));
                    motion->unk_0A = motion->unk_0A + rsin(menu->unk_22 << 5);
                    exit_tilt = appearance->angle_x;
                    appearance->angle_x = (u16) (exit_tilt + ((s32) (0x1000
                        - exit_tilt) / (s16) menu->unk_22));
                    exit_shade = appearance->color.c.b;
                    scale_y = appearance->scale_x;
                    faded_shade = exit_shade + ((s32) (0 - exit_shade) / (s16) menu->unk_22);
                    appearance->color.c.b = faded_shade;
                    appearance->color.c.g = faded_shade;
                    appearance->color.c.r = faded_shade;
                    scale_z = appearance->scale_y;
                    appearance->scale_x = (u16) (scale_y + ((s32) (0x200
                        - scale_y) / (s16) menu->unk_22));
                    appearance->scale_y = (u16) (scale_z + ((s32) (0x200
                        - scale_z) / (s16) menu->unk_22));
                    motion->unk_16 = (u16) (motion->unk_16 * 2);
                    side_ptr = (s32 *)0x80080000;
                    exit_left = (u16) menu->unk_22 - 1;
                    menu->unk_22 = exit_left;
                } else {
                    side_ptr = (s32 *)0x80080000;
                    exit_left = (u16) menu->unk_22 - 1;
                    menu->unk_22 = exit_left;
                }
                if ((exit_left << 0x10) <= 0) {
                    s32 object_or_flags;
                    s32 flags_or_page;
                    s32 object_or_state;

                    ((S_8002520C_0_pre *)menu)[-1].unk_00 = (u16) (((S_8002520C_0_pre *)menu)[-1].unk_00 | 0x8000);
                    flags_or_page = ((S_8002520C_17 *)side_ptr)->unk_14A0;
                    object_or_state = (s32) menu->unk_08;
                    object_or_flags = flags_or_page | 0x8000;
                    ((S_8002520C_17 *)side_ptr)->unk_14A0 = object_or_flags;
                    if (object_or_state != 0) {
                        ((S_8002520C_18 *)((void *) object_or_state))->unk_1E =
                            (u16) (((S_8002520C_18 *)((void *) object_or_state))->unk_1E | 0x8000);
                    }
                    side_count = 0;
                    side_data = side_ptr;
                    side_ptr = (s32 *)menu;
                    do {
                        object_or_flags = (s32) ((S_8002520C_17 *)side_ptr)->unk_0C;
                        if (object_or_flags != 0) {
                            s32 saved_flags;
                            saved_flags = ((S_8002520C_8 *)((void *) object_or_flags))->unk_1E;
                            object_or_state = ((S_8002520C_19 *)side_data)->unk_14A0;
                            saved_flags |= 0x8000;
                            object_or_state |= 0x8000;
                            ((S_8002520C_8 *)((void *) object_or_flags))->unk_1E = (u16) saved_flags;
                            ((S_8002520C_19 *)side_data)->unk_14A0 = object_or_state;
                        }
                        side_count += 1;
                        side_ptr += 1;
                    } while (side_count < 2);
                    side_count = (s32) menu->unk_14;
                    if (side_count != 0) {
                        flags_or_page = (s32) 0x80080000;
                        object_or_state = ((S_8002520C_20 *)((void *) side_count))->unk_1E;
                        object_or_flags = ((S_8002520C_21 *)((s32 *) flags_or_page))->unk_14A0;
                        object_or_state |= 0x8000;
                        object_or_flags |= 0x8000;
                        ((S_8002520C_20 *)((void *) side_count))->unk_1E = (u16) object_or_state;
                        ((S_8002520C_21 *)((s32 *) flags_or_page))->unk_14A0 = object_or_flags;
                    }
                }
            break;
    }
}

/* Fades a directional actor sprite in and out with the selection menu while updating its facing animation. */
void update_directional_object_fade(void *state_arg, void *buffer_arg, void *obj_arg)
{
    S_80025A14_0 *state;
    u16 update_count;
    s32 fade_ticks;
    S_80025A14_1 *buffer = buffer_arg;
    u16 render_flags;
    s8 phase;
    u8 fade_in_value;
    u8 fade_in_value_2;
    u8 fade_out_value;
    u8 current_phase;
    s16 unit_scale;
    s16 direction;
    void *owner;

    update_count = (*(u16 *)selection_animation_counters);
    state = state_arg;
    update_count++;
    (*(u16 *)selection_animation_counters) = update_count;
    phase = state->unk_72;
    switch (phase) {
    case PREVIEW_FADE_INIT:
        unit_scale = 0x1000;
        buffer->unk_02 = 0;
        buffer->unk_06 = 0;
        buffer->unk_0A = 0;
        ((S_80025A14_2 *)obj_arg)->unk_1E = unit_scale;
        ((S_80025A14_2 *)obj_arg)->unk_1C = unit_scale;
        ((S_80025A14_2 *)obj_arg)->unk_0E = 0;
        ((S_80025A14_2 *)obj_arg)->unk_0D = 0;
        ((S_80025A14_2 *)obj_arg)->unk_0C = 0;
        ((S_80025A14_2 *)obj_arg)->unk_28 = reference_tile_object.render_attributes;
        ((S_80025A14_2 *)obj_arg)->unk_14 = reference_tile_object.sprite_flags & 0xFFFC;
        ((S_80025A14_2 *)obj_arg)->unk_2C = player_camera_reset_frames;
        ((S_80025A14_2 *)obj_arg)->unk_14 |= 0x200;
        state->unk_73 = 8;
        state->unk_72 = state->unk_72 + 1;
                        /* fall through */
    case PREVIEW_FADE_IN:
        fade_ticks = (s32)state->unk_73;
        if (fade_ticks != 0) {
            fade_in_value = ((S_80025A14_2 *)obj_arg)->unk_0E;
            fade_in_value += (0x40 - fade_in_value) / fade_ticks;
            ((S_80025A14_2 *)obj_arg)->unk_0E = fade_in_value;
            ((S_80025A14_2 *)obj_arg)->unk_0D = fade_in_value;
            ((S_80025A14_2 *)obj_arg)->unk_0C = fade_in_value;
        }
        fade_in_value_2 = state->unk_73 - 1;
        state->unk_73 = fade_in_value_2;
        if ((s8)fade_in_value_2 <= 0) {
            ((S_80025A14_2 *)obj_arg)->unk_0E = 0x40;
            ((S_80025A14_2 *)obj_arg)->unk_0D = 0x40;
            ((S_80025A14_2 *)obj_arg)->unk_0C = 0x40;
            current_phase = state->unk_72;
            state->unk_73 = 0;
            state->unk_72 = current_phase + 1;
        }
                        /* fall through */
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            state->unk_73 = 8;
            buffer->unk_16 = 8;
            current_phase = state->unk_72;
            state->unk_72 = current_phase + 1;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_ticks = (s32)state->unk_73;
        if (fade_ticks != 0) {
            fade_out_value = ((S_80025A14_2 *)obj_arg)->unk_0E;
            fade_out_value += (0 - fade_out_value) / fade_ticks;
            ((S_80025A14_2 *)obj_arg)->unk_0E = fade_out_value;
            ((S_80025A14_2 *)obj_arg)->unk_0D = fade_out_value;
            ((S_80025A14_2 *)obj_arg)->unk_0C = fade_out_value;
        }
        fade_out_value = state->unk_73 - 1;
        state->unk_73 = fade_out_value;
        if ((s8)fade_out_value <= 0) {
            current_phase = state->unk_72;
            state->unk_72 = current_phase + 1;
        }
        break;
    default:
        return;
    }

    owner = state->unk_58;
    owner = ((S_80025A14_4_pre *)owner)[-1].unk_00;
    direction = ((((S_80025A14_4 *)owner)->unk_1A + 0x500) >> 9) & 7;
    if (state->unk_46 != direction) {
        state->unk_46 = direction;
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(obj_arg, ((u8 *)((S_80025A14_2 *)obj_arg)->unk_2C)[direction],
                      ((S_80025A14_2 *)obj_arg)->unk_04, 2);
    }
    step_actor_animation(obj_arg, 2);
    if (dir_sprite_flag[direction] != 0) {
        render_flags = ((S_80025A14_2 *)obj_arg)->unk_14 | 1;
    } else {
        render_flags = ((S_80025A14_2 *)obj_arg)->unk_14 & 0xFFFE;
    }
    ((S_80025A14_2 *)obj_arg)->unk_14 = render_flags;
    return;
}

/* Moves and fades a familiar preview, draws it with the menu rotation, and dims the unselected familiar. */
void update_preview_monster_fade(void *object_arg, void *position_arg, SpriteFrameState *sprite_arg) {
    s16 move_ticks;
    s32 start_y;
    s32 move_ticks_left;
    s32 draw_scale;
    s32 direction;
    s8 fade_out_ticks;
    s8 fade_out_left;
    s8 state;
    u16 saved_render_value;
    u16 update_count;
    u8 fade_in_left;
    u8 fade_out_level;
    u8 next_fade_out;
    u8 fade_in_level;
    u8 next_fade_in;
    s32 red;
    s32 green;
    s32 blue;
    u16 *direction_table;
    S_80025C94_1 *motion;
    S_80025C94_0 *object;
    SpriteFrameState *sprite;
    S_80025C94_3 *position;
    S_80025C94_5 *appearance;
    GameWork *render_context;
    void *object_ptr;
    void *fade_in_ticks;

    update_count = (*(u16 *)selection_animation_counters);
    object_ptr = object_arg;
    motion = object_ptr;
    position = position_arg;
    sprite = sprite_arg;
    object = motion;
    (*(u16 *)selection_animation_counters) = update_count + 1;
    render_context = &g_game_work;
    state = object->unk_72;
    switch (state) {
    case PREVIEW_FADE_INIT:
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0U;
        sprite->color.c.g = 0U;
        sprite->color.c.r = 0U;
        object->unk_73 = 8;
        object->unk_2A = 0x400;
        direction_table = (u16 *)0x80010000;
        direction = (((S_80025C94_6 *)((s8 *)direction_table + (object->unk_6A * 2)))->unk_2094 + 2) & 7;
        position->unk_00.unsigned_parts.integer = direction_x_offsets[direction];
        start_y = direction_y_offsets[direction];
        position->unk_0A = 0;
        position->unk_04.unsigned_parts.integer = start_y;
        sprite->tile_x = (u8) (dir_step_x[direction] + 1);
        sprite->tile_y = (u8) (dir_step_y[direction] + 1);
        object->unk_72 = object->unk_72 + 1;
    case PREVIEW_FADE_IN:
        fade_in_ticks = (void *) object->unk_73;
        if (fade_in_ticks != NULL) {
            fade_in_level = sprite->color.c.b;
            next_fade_in = fade_in_level + ((s32) (0x80 - fade_in_level) / (s32) fade_in_ticks);
            sprite->color.c.b = next_fade_in;
            sprite->color.c.g = next_fade_in;
            sprite->color.c.r = next_fade_in;
        }
        fade_in_left = object->unk_73 - 1;
        object->unk_73 = fade_in_left;
        if ((fade_in_left << 0x18) <= 0) {
            sprite->color.c.b = 0x80U;
            sprite->color.c.g = 0x80U;
            sprite->color.c.r = 0x80U;
            object->unk_73 = 0U;
            object->unk_72 = object->unk_72 + 1;
        }
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            object->unk_73 = 8U;
            position->unk_16 = 8;
            object->unk_72 = object->unk_72 + 1;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_out_ticks = object->unk_73;
        if (fade_out_ticks != 0) {
            fade_out_level = sprite->color.c.b;
            next_fade_out = fade_out_level + ((s32) (0 - fade_out_level) / fade_out_ticks);
            sprite->color.c.b = next_fade_out;
            sprite->color.c.g = next_fade_out;
            sprite->color.c.r = next_fade_out;
        }
        fade_out_left = object->unk_73 - 1;
        object->unk_73 = fade_out_left;
        if ((fade_out_left << 0x18) <= 0) {
            object->unk_72 = object->unk_72 + 1;
        }
        break;
    default:
        motion->unk_96 = 0;
        return;
    }
    move_ticks = motion->unk_96;
    if (move_ticks != 0) {
        position->unk_00.v = (s32) (position->unk_00.v + ((s32) ((((sprite->tile_x - 1) << 6)
            - (s16) position->unk_00.unsigned_parts.integer) << 0x10) / move_ticks));
        position->unk_04.v = (s32) (position->unk_04.v + ((s32) ((((sprite->tile_y - 1) << 6)
            - (s16) position->unk_04.unsigned_parts.integer) << 0x10) / (s16) motion->unk_96));
        move_ticks_left = (u16) motion->unk_96 - 1;
        motion->unk_96 = move_ticks_left;
        if ((move_ticks_left << 0x10) <= 0) {
            motion->unk_96 = 0;
        }
    }
    if (object->unk_14 & 0x40000) {
        motion->unk_92 = -0x20;
    } else {
        motion->unk_92 = 0;
    }
    motion->unk_9D = 0;
    appearance = ((S_80025C94_7_pre *)(object->unk_58))[-1].unk_00;
    saved_render_value = ((u16)render_context->view.camera_rotation.parts.viewAngle);
    render_context->view.camera_rotation.parts.viewAngle = (u16) appearance->unk_1A;
    sprite->flags = (u16) (sprite->flags & 0xFFBF);
    position->unk_00.unsigned_parts.integer = (u16) (position->unk_00.unsigned_parts.integer + 0x100);
    position->unk_04.unsigned_parts.integer = (u16) (position->unk_04.unsigned_parts.integer + 0x100);
    if ((*(s16 *)selection_blink_target) == object->unk_6A) {
        draw_scale = ((*selection_blink_timer) << 9) + 0x400;
        object->unk_2A = draw_scale;
    } else {
        object->unk_2A = 0x400;
    }
    object->unk_5C(motion, position, sprite, motion);
    position->unk_00.unsigned_parts.integer = (u16) (position->unk_00.unsigned_parts.integer - 0x100);
    position->unk_04.unsigned_parts.integer = (u16) (position->unk_04.unsigned_parts.integer - 0x100);
    render_context->view.camera_rotation.parts.viewAngle = saved_render_value;
    object->unk_88 = 0;
    red = appearance->unk_0C;
    if (object->unk_6A != ((S_80025C94_7 *)(object->unk_58))->unk_26) {
        red = red >> 1;
    }
    sprite->color.c.r = red;
    green = appearance->unk_0D;
    if (object->unk_6A != ((S_80025C94_7 *)(object->unk_58))->unk_26) {
        green = green >> 1;
    }
    sprite->color.c.g = green;
    blue = appearance->unk_0E;
    if (object->unk_6A != ((S_80025C94_7 *)(object->unk_58))->unk_26) {
        blue = blue >> 1;
    }
    sprite->color.c.b = blue;
    return;
}

/* Restores the previous menu entry's directional tile offsets and updates the selection index in both
   linked states. */
void switch_selected_preview(void *object, s16 new_index) {
    s16 old_index;
    s32 entry_index;
    s32 direction;
    S_800260C8_2 *entry_offsets;
    S_800260C8_3 *linked_state;
    S_800260C8_0 *index_state;
    void *entries;
    ResidentPage *resident_page;

    index_state = object + 0x20;
    old_index = index_state->unk_26;
    if (old_index != new_index) {
        entries = ((S_800260C8_1 *)object)->unk_20;
        if (entries != NULL) {
            ((S_800260C8_6 *)(((S_800260C8_4 *)(((old_index * 4) + entries)))->unk_0C))->unk_B6 = 4;
            resident_page = (ResidentPage *)0x80010000;
            entry_index = index_state->unk_26;
            entry_offsets = ((S_800260C8_7 *)(((S_800260C8_5 *)(((entry_index * 4)
                + ((S_800260C8_1 *)object)->unk_20)))->unk_0C))->unk_0C;
            direction = (resident_page->table[entry_index] + 2) & 7;
            entry_offsets->unk_24 = dir_step_x[direction] + 1;
            entry_offsets->unk_25 = dir_step_y[direction] + 1;
        }
        index_state->unk_26 = new_index;
        linked_state = ((S_800260C8_1 *)object)->unk_20;
        if (linked_state != NULL) {
            linked_state->unk_26 = new_index;
        }
    }
}

/* Creates familiar direction-preview objects, or closes the menu and waits for its children to stop
   updating. */
void update_selection_menu_controller(S_80026190_0 *owner)
{
    u32 state;
    s32 stop_state;
    s32 source_slot;
    s32 object_or_kind;
    s32 signed_kind;
    s32 shifted_kind;
    s32 parent_value;
    s32 entity_flags;
    s32 flags_mask;
    s32 clear_pairs_left;
    u16 spawn_bits;
    u16 owner_bits;
    u16 child_bits;
    u16 alloc_bits;
    s32 cleanup_flags;
    s32 alloc_flags;
    register void *entity_arg;
    S_80026190_5 *child;
    void *status_page;
    s32 mode;
    S_80026190_15 *flag_page;
    S_80026190_8 *cleanup_page;
    GameWork *status;
    ActorRecord *source;
    SpriteFrameState *parent;
    S_80026190_2 *main_child;
    S_80026190_3 *aux_child;
    void *child_object;
    void *alloc_container;
    void *setup_container;
    s32 mask_work;
    void *spawn_container;
    S_80026190_13 *spawn_child;
    ObjectNodeHeader *spawn_resource;
    MonsterFactory factory;
    S_80026190_17 *entity;

    status_page = &g_game_work;
    state = owner->unk_1C;
    stop_state = 2;
    if (state == stop_state) {
        if ((*selection_animation_counters) == 0) {
            (*(u16 *)((u8 *)owner + -2)) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        (*selection_animation_counters) = 0;
        return;
    }

    status = status_page;
    if (status->buttons & 0x20) {
        main_child = owner->unk_00;
        if (main_child != NULL) {
            main_child->unk_1C = SELECTION_MENU_WAIT_CHILDREN;
        }
        aux_child = owner->unk_04;
        if (aux_child != NULL) {
            aux_child->unk_0E = SELECTION_SHADE_OUT_INIT;
        }
        selection_menu_closing = 1;
        owner->unk_1C = stop_state;
        (*selection_animation_counters) = 0;
        enqueue_script_message_command();
        return;
    }

    if (state != 0) {
        return;
    }

    object_or_kind = (s32)allocate_flagged_object_node(0x12);
    if (object_or_kind == 0) {
        return;
    }
    ((S_80026190_4 *)((void *)object_or_kind))->unk_10.s = (void *)update_selection_menu_animation;
    child = (S_80026190_5 *)((u8 *)object_or_kind + 0x20);
    owner->unk_00 = child;
    child->unk_26 = owner->unk_26;

    child_object = allocate_flagged_object_node(0x112);
    child->unk_08 = child_object;
    if (child_object == NULL) {
        alloc_container = owner->unk_00;
        alloc_bits = NODE_HEADER(alloc_container)->flags;
        (NODE_HEADER(alloc_container)->flags) = alloc_bits | 0x8000;
        alloc_flags = object_flag_block.flags;
        owner->unk_00 = NULL;
        alloc_flags |= 0x8000;
        object_flag_block.flags = alloc_flags;
        return;
    }

    object_or_kind = (s32)child_object;
    ((S_80026190_4 *)((void *)object_or_kind))->unk_10.s = (void *)update_directional_object_fade;
    ((S_80026190_4 *)((void *)object_or_kind))->unk_78 = owner->unk_00;
    if ((child->unk_14 = create_selection_blink_sprite((s32)child)) == NULL) {
        setup_container = owner->unk_00;
        owner_bits = NODE_HEADER(setup_container)->flags;
        cleanup_page = (S_80026190_8 *)0x80080000;
        NODE_HEADER(setup_container)->flags = owner_bits | 0x8000;
        owner->unk_00 = NULL;
        mask_work = (s32)(child->unk_08);
        cleanup_flags = cleanup_page->unk_14A0;
        child_bits = ((S_80026190_9 *)((void *)mask_work))->unk_1E;
        cleanup_flags |= 0x8000;
        cleanup_page->unk_14A0 = cleanup_flags;
        ((S_80026190_9 *)((void *)mask_work))->unk_1E = child_bits | 0x8000;
        child->unk_08 = NULL;
        return;
    }

    for (source_slot = 0; source_slot < 2; source_slot++) {
    flag_page = (S_80026190_15 *)0x80080000;
    /* BYTES: The preview walks the two adjacent familiar slots in one indexed load. */
    source = *(ActorRecord **)((unsigned long)&dungeon_actor_ring_anchor->unk_AC.address +
                             source_slot * sizeof(dungeon_actor_ring_anchor->unk_AC));
    if (source != NULL) {
        object_or_kind = 0x1E;
        if (!(source->flags14 & 0x20000000)) {
            object_or_kind = source->species;
        }
        if (source->species == 0x2E) {
            object_or_kind = (u16)source->unk_A8;
            set_troll_spawn_variant_code(source);
        } else {
            set_troll_spawn_variant_code(source);
        }

        mode = GAME_STATE->dungeon_mode_state;
        if (mode == 1) {
            if ((s16)object_or_kind == 2) {
                object_or_kind = 0x39;
            }
        }
        shifted_kind = object_or_kind << 16;
        signed_kind = shifted_kind >> 16;

        factory = load_monster_code_module(signed_kind, find_or_retain_sprite_resource_slot(signed_kind, 3), 1);
        drain_cd_command_queue();
        entity = factory(1, 0, 0, source->ground_height);

        mode = GAME_STATE->dungeon_mode_state;
        if ((mode == 1) && (signed_kind == 0x39)) {
            object_or_kind = 2;
        }

        if (entity == NULL) {
            spawn_container = owner->unk_00;
            NODE_HEADER(spawn_container)->flags |= NODE_REMOVE;
            owner->unk_00 = NULL;

            spawn_child = child->unk_08;
            spawn_child->unk_1E |= 0x8000;
            child->unk_08 = NULL;

            spawn_resource = child->unk_14;
            spawn_resource->flags |= 0x8000;

            parent_value = flag_page->unk_14A0.s;
            entity_arg = child->unk_0C;
            child->unk_14 = NULL;
            flags_mask = parent_value | 0x8000;
            flag_page->unk_14A0.u = flags_mask;
            if (entity_arg != NULL) {
                spawn_bits = ((S_80026190_16 *)entity_arg)->unk_1E;
                flag_page->unk_14A0.s = flags_mask;
                ((S_80026190_16 *)entity_arg)->unk_1E = spawn_bits | 0x8000;
                child->unk_0C = NULL;
            }
            return;
        }

        func_80042640(entity, (s16)object_or_kind);
        entity->unk_14 = 0;
        entity->unk_1C = 0;
        copy_entity_record(entity, source);

        entity->unk_13 = object_or_kind;
        for (clear_pairs_left = 3; clear_pairs_left >= 0; clear_pairs_left--) {
            ((u8 *)entity)[clear_pairs_left * 2 + 0x2C] = 0;
            ((u8 *)entity)[clear_pairs_left * 2 + 0x2D] = 0;
        }

        mask_work = 0xBFFFFFFF;
        entity_arg = entity;
        entity_flags = 0x64;
        entity->unk_25 = entity_flags;
        entity->unk_88 = 0;
        entity->unk_1C &= ~0x1EF8;
        entity->unk_1C &= mask_work;
        entity->unk_1C |= 0x40000;
        unlink_entity_node(entity_arg);

        flags_mask = source->flags14;
        parent = NODE_HEADER(entity)->sprite;
        flags_mask &= 0x20000000;
        if (flags_mask) {
            parent_value = get_entity_class(source) << 2;
            parent->clut = parent_value;
        } else {
            parent_value = NODE_HEADER(source)->sprite->clut;
            parent->clut = parent_value;
        }

        object_or_kind = (s32)entity - 0x20;
        *(s32 *)((u8 *)child + (source_slot * 4) + 0xC) = object_or_kind;
        entity->unk_5C = ((S_80026190_4 *)((void *)object_or_kind))->unk_10.u | 0x80000000;
        entity->unk_58 = owner->unk_00;
        entity->unk_6A = source_slot;
        unlink_node((void *)object_or_kind);
        retire_tracked_effect_by_id(NODE_HEADER(entity));
        update_map_cell_flags_with_item_limit(parent->tile_x, parent->tile_y, 0x300);
        entity->unk_87 = 0xFF;
        ((S_80026190_4 *)((void *)object_or_kind))->unk_10.s = (void *)update_preview_monster_fade;
    }
    }

    object_or_kind = (s32)allocate_flagged_object_node(0x212);
    if (object_or_kind != 0) {
        ((S_80026190_4 *)((void *)object_or_kind))->unk_10.s = (void *)update_selection_menu_shade;
        owner->unk_04 = (u8 *)object_or_kind + 0x20;
    }
    owner->unk_1C++;

    return;
}
/* Sets up a shaded rectangle, fades its center to gray over eight updates, and fades it out when state
   3 is set. */
void update_selection_menu_shade(MenuFadeRect *effect, ObjectPosition *control)
{
    s16 state;
    s16 dark_frames;
    s16 light_frames;
    s16 dark_frames_left;
    s16 light_frames_left;
    u8 dark_color;
    u8 dark_next_color;
    u8 light_color;
    u8 light_next_color;

    state = effect->state;
    switch (state) {
    case SELECTION_SHADE_INIT:
        register_node((u8 *)effect - 0x20, &queue_four_shaded_quadrants);
        effect->x = 0x50;
        effect->extent_x = 0xA0;
        effect->y = 0x58;
        effect->extent_y = 0xB0;
        control->z.w.i = 0x40;
        effect->frames_left = 8;
        effect->state = effect->state + 1;
                        /* fall through */
    case SELECTION_SHADE_IN:
        light_frames = effect->frames_left;
        if (light_frames != 0) {
            light_color = effect->color.c.b;
            light_next_color =
                light_color + ((0x60 - light_color) / light_frames);
            effect->color.c.b = light_next_color;
            effect->color.c.g = light_next_color;
            effect->color.c.r = light_next_color;
        }
        light_frames_left = effect->frames_left - 1;
        effect->frames_left = light_frames_left;
        if ((light_frames_left << 0x10) > 0) {
            return;
        }
        effect->color.c.b = 0x60;
        effect->color.c.g = 0x60;
        effect->color.c.r = 0x60;
        effect->state = effect->state + 1;
        return;
    case SELECTION_SHADE_OUT_INIT:
        effect->frames_left = 8;
        effect->state = effect->state + 1;
                        /* fall through */
    case SELECTION_SHADE_OUT:
        dark_frames = effect->frames_left;
        if (dark_frames != 0) {
            dark_color = effect->color.c.b;
            dark_next_color = dark_color + ((0 - dark_color) / dark_frames);
            effect->color.c.b = dark_next_color;
            effect->color.c.g = dark_next_color;
            effect->color.c.r = dark_next_color;
        }
        dark_frames_left = effect->frames_left - 1;
        effect->frames_left = dark_frames_left;
        if ((dark_frames_left << 0x10) > 0) {
            return;
        }
        ((ObjectStatusPrefix16 *)effect)[-1].flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    default:
        return;
    }
}

/* Creates a selection menu controller, sets the initial value, and starts its message mode and script. */
void *create_selection_menu_controller(s16 initialValue) {
    S_800267F0_0 *object;

    selection_menu_closing = 0;
    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        object->unk_10 = (void *)update_selection_menu_controller;
        object->unk_46 = initialValue;
        set_message_mode(2);
        call_message_mode_handler();
        submit_script_with_registered_context(&familiar_position_prompt_text);
    }
    return object;
}
/* Projects a three-by-three terrain preview and its actor sprites, then restores the view transform. */
s32 render_three_by_three_terrain_grid(Objects *objects, ViewPosition *view_position, RenderParams *render_params)
{
    s16 saved_rotation[4];
    s16 saved_position[4];
    SVECTOR *materials;
    s32 col;
    s32 row;
    s32 cell_index;
    Geometry *geometry;
    Vert *vertices;
    RenderState *render_state;
    MenuMeshCell *cells;
    Scratch *scratch;
    DrawBuffer *draw_buffer;
    DrawBuffer *active_buffer;
    POLY_FT4 *prim;
    Face *face;
    SpriteFrameState *sprite_data;
    ObjectNodeHeader *main_object;
    ObjectNodeHeader *main_entry;
    ObjectNodeHeader *extra_entry;
    ObjectNodeHeader *extra_object;
    ObjectNodeHeader *sprite;
    u32 x1_shifted;
    s32 x1_masked;
    u32 packed2;
    u32 x3;
    u32 x3_shifted;
    u32 x3_masked;
    u32 packed3;
    u32 vert0_ref;
    s16 height0;
    s32 height1;
    s32 height2;
    s32 height3;
    s32 cell_x;
    s32 object_index;
    s32 depth;
    u32 vert3_ref_y;
    u32 vert1_ref_y;
    u32 vert2_y;
    s32 vert0_y;
    u32 y1_high;
    u32 y3_high;
    u32 y2_high;
    u32 height_bias;
    s32 vert3_y;

    geometry = (Geometry *)&scene_geometry[0];
    vertices = geometry->vertices;
    materials = geometry->materials;
    PushMatrix();
    {
        union { s32 value; } cell_y = {0};
        cell_y.value = -0x60;
        scratch = (Scratch *)0x1F800000;
        scratch->view_w = render_params->width;
        scratch->view_h = render_params->height;
        scratch->view_mid = (s32) (render_params->width + render_params->height) >> 1;
        render_state = (RenderState *)&g_game_work;
        cells = &menu_mesh_cells[0];
        scratch->eye[0] = view_position->x;
        scratch->eye[1] = view_position->y;
        scratch->eye[2] = view_position->z;
        TransMatrix(scratch->matrix, &scratch->eye[0]);
        RotMatrix(render_params->rotation, scratch->matrix);
        ScaleMatrix(scratch->matrix, &scratch->view_w);
        SetRotMatrix(scratch->matrix);
        SetTransMatrix(scratch->matrix);
        draw_buffer = render_state->draw_buffer;
        scratch->ot = (s32) draw_buffer->ot;
        prim = draw_buffer->prim;
        scratch->vertices[0].xy = 0;
        scratch->vertices[0].z = 0;
        scratch->depth_base = RotTransPers(&scratch->vertices[0].xy, &scratch->projected_origin, &scratch->out0, &scratch->out1) - 0x27;
        row = 0;
        cell_index = 0;
        do {
            union { u32 value; } mesh_index = {0};
            union { u32 value; } packed0 = {0};
            union { u32 value; } x1 = {0};
            union { u32 value; } packed1 = {0};
            union { u32 value; } vert0_addr = {0};
            union { u32 value; } vert1_addr = {0};
            union { u32 value; } vert2_addr = {0};
            union { u32 value; } vert2_ref = {0};
            union { u32 value; } vert3_addr = {0};
            union { u32 value; } index1 = {0};
            union { u32 value; } index1_xy = {0};
            union { u32 value; } index2 = {0};
            union { u32 value; } index3 = {0};
            union { u32 value; } y0_high = {0};
            union { s32 value; } facing = {0};
            cell_x = -0x60;
            col = 0;
            do {
                mesh_index.value = menu_mesh_cells[cell_index].idx;
                if (mesh_index.value != 0) {
                    face = geometry->faces[mesh_index.value];
                    for (;;) {
                        vert0_addr.value = face->i0 * 8 + (u32)vertices;
                        packed0.value = ((Vert *)vert0_addr.value)->x;
                        packed0.value = packed0.value + cell_x;
                        packed0.value = packed0.value & 0xFFFF;
                        vert0_y = ((Vert *)vert0_addr.value)->y;
                        y0_high.value = (cell_y.value + vert0_y) << 0x10;
                        packed0.value = packed0.value | y0_high.value;
                        *(s32 *)&scratch->vertices[0].xy = packed0.value; /* BYTES: Direct XY member stores move the face-index reads. */
                        /* BYTES: Raw offset loads preserve gcc 2.7.2 face-index scheduling. */
                        vert2_ref.value = *(u16 *)((u8 *)face + 4);
                        vert3_ref_y = *(u16 *)((u8 *)face + 6);
                        vert0_ref = *(u16 *)face;
                        index1_xy.value = face->i1;
                        vert1_ref_y = index1_xy.value * 8 + (u32)vertices;
                        x1.value = *(u16 *)vert1_ref_y; /* BYTES: Member load changes register scheduling. */
                        vert1_ref_y = ((Vert *)vert1_ref_y)->y;
                        vert2_ref.value = vert2_ref.value << 3;
                        vert2_ref.value = vert2_ref.value + (u32)vertices;
                        vert3_ref_y = vert3_ref_y << 3;
                        vert3_ref_y = vert3_ref_y + (u32)vertices;
                        vert0_ref = vert0_ref * 8;
                        vert0_ref = vert0_ref + (u32)vertices;
                        x1_shifted = x1.value + cell_x;
                        x1_shifted &= 0xFFFF;
                        x1_masked = (u16)x1_shifted;
                        y1_high = (cell_y.value + vert1_ref_y) << 0x10;
                        packed1.value = x1_masked | y1_high;
                        packed2 = ((Vert *)vert2_ref.value)->x;
                        vert2_y = ((Vert *)vert2_ref.value)->y;
                        x3 = ((Vert *)vert3_ref_y)->x;
                        height0 = ((Vert *)vert0_ref)->w;
                        height_bias = menu_mesh_cells[cell_index].bias;
                        height0 = height0 - height_bias;
                        vert3_ref_y += 2;
                        vert3_y = *(s16 *)vert3_ref_y; /* BYTES: Displaced member load changes register allocation. */
                        packed2 = packed2 + cell_x;
                        packed2 = packed2 & 0xFFFF;
                        y2_high = (cell_y.value + vert2_y) << 0x10;
                        packed2 = packed2 | y2_high;
                        x3_shifted = x3 + cell_x;
                        x3_masked = x3_shifted & 0xFFFF;
                        scratch->vertices[0].z = height0;
                        index1.value = face->i1;
                        vert1_addr.value = index1.value * 8 + (u32)vertices;
                        y3_high = (cell_y.value + vert3_y) << 0x10;
                        height1 = *(u16 *)((u8 *)vert1_addr.value + 4); /* BYTES: Member load changes register scheduling. */
                        /* BYTES: Direct XY member store moves surrounding face-index reads. */
                        *(s32 *)&scratch->vertices[1].xy = packed1.value;
                        height1 = height1 - menu_mesh_cells[cell_index].bias;
                        scratch->vertices[1].z = height1;
                        index2.value = *(u16 *)((u8 *)face + 4); /* BYTES: Member load moves face-index scheduling. */
                        vert2_addr.value = index2.value * 8 + (u32)vertices;
                        height2 = ((Vert *)vert2_addr.value)->w;
                        /* BYTES: Direct XY member store moves surrounding face-index reads. */
                        *(s32 *)&scratch->vertices[2].xy = packed2;
                        height2 = height2 - menu_mesh_cells[cell_index].bias;
                        scratch->vertices[2].z = height2;
                        index3.value = face->i3;
                        vert3_addr.value = index3.value * 8 + (u32)vertices;
                        packed3 = x3_masked | y3_high;
                        scratch->vertices[3].xy = packed3;
                        height3 = ((Vert *)vert3_addr.value)->w;
                        height3 = height3 - menu_mesh_cells[cell_index].bias;
                        scratch->vertices[3].z = height3;
                        facing.value = func_800656C0(&scratch->vertices[0].xy, &scratch->vertices[1].xy, &scratch->vertices[2].xy, &scratch->vertices[3].xy,
                                          &prim->x0, &prim->x1, &prim->x2, &prim->x3,
                                          &scratch->out0, &scratch->depth, &scratch->out1);
                        scratch->facing = facing.value;
                        if (facing.value > 0) {
                            depth = scratch->depth - scratch->depth_base;
                            scratch->depth = depth;
                            if ((u32) (depth - 1) < 0x1DF) {
                                NormalColorCol(&materials[face->tex], &render_state->blend, (CVECTOR *)&prim->r0);
                                /* BYTES: The first UV pair and palette selector are stored together from the face word. Separate members split that store into three. */
                                *(s32 *)&prim->u0 = face->a;
                                /* BYTES: The second UV pair and texture-page selector are stored together from the face word. Separate members split that store into three. */
                                *(s32 *)&prim->u1 = face->b;
                                /* BYTES: The packed face UV pair is stored together. Separate members generate two byte stores. */
                                *(u16 *)&prim->u2 = face->u2;
                                /* BYTES: The packed face UV pair is stored together. Separate members generate two byte stores. */
                                *(u16 *)&prim->u3 = face->u3;
                                if (render_params->color[0] != 0x80) {
                                    prim->r0 = (prim->r0 * render_params->color[0]) >> 7;
                                    prim->g0 = (prim->g0 * render_params->color[1]) >> 7;
                                    prim->b0 = (prim->b0 * render_params->color[2]) >> 7;
                                }
                                ((GpuLinkTag *)&prim->tag)->len = 9;
                                AddPrim(scratch->ot + scratch->depth * 4, prim);
                                prim += 1;
                            }
                        }
                        if ((face->flags & 0x80FF) == 0x8001) {
                            break;
                        }
                        face += 1;
                    }
                }
                cells[cell_index].bias = 0;
                cell_x += 0x40;
                col += 1;
                cell_index += 1;
            } while (col < 3);
            cell_y.value += 0x40;
            row += 1;
        } while (row < 3);

        active_buffer = render_state->draw_buffer;
        active_buffer->prim = prim;
        saved_rotation[0] = render_state->rotation[0];
        saved_rotation[1] = render_state->rotation[1];
        saved_rotation[2] = render_state->rotation[2];
        saved_position[0] = render_state->position[0];
        saved_position[1] = render_state->position[1];
        saved_position[2] = render_state->position[2];
        render_state->position[0] = 0;
        render_state->position[1] = 0;
        render_state->position[2] = 0;
        render_state->rotation[0] = render_params->rotation[0];
        render_state->rotation[1] = render_params->rotation[1];
        render_state->rotation[2] = render_params->rotation[2];

        if (objects->main != 0) {
            scratch->clear = 0;
            main_object = objects->main;
            project_sprite_commands(NODE_BODY(main_object), main_object->position, main_object->sprite, (s16) scratch->depth_base);
            main_entry = objects->main;
            D_8002713A[0] = -2;
            render_camera_facing_sprite(main_entry->position, main_entry->sprite, -2, scratch->depth_base);
        }
        object_index = 0;
        do {
            if (objects->extra[object_index] != 0) {
                scratch->clear = 0;
                extra_object = objects->extra[object_index];
                project_sprite_commands(NODE_BODY(extra_object), extra_object->position, extra_object->sprite, (s16) scratch->depth_base);
                extra_entry = objects->extra[object_index];
                render_camera_facing_sprite(extra_entry->position, extra_entry->sprite, 0, scratch->depth_base);
            }
            object_index += 1;
        } while (object_index < 2);

        sprite = objects->sprite;
        if (sprite != 0) {
            sprite_data = sprite->sprite;
            if (!(sprite_data->flags & 0x80)) {
                draw_sprite_clipped(NODE_BODY(sprite), sprite->position, sprite_data, (s16) scratch->depth_base);
            }
        }
        render_state->position[0] = saved_position[0];
        render_state->position[1] = saved_position[1];
        render_state->position[2] = saved_position[2];
        render_state->rotation[0] = saved_rotation[0];
        render_state->rotation[1] = saved_rotation[1];
        render_state->rotation[2] = saved_rotation[2];
        PopMatrix();
        return 0;
    }
}
#undef S16
#undef U16
#undef S32

/*
 * Writes negated camera X/Y rotations and zero Z rotation to scratchpad, then renders the
 * projected sprite with the supplied depth bias arguments.
 */
void render_camera_facing_sprite(ObjectPosition *position, SpriteFrameState *sprite, s16 call_mode, s32 call_extra)
{
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *g = &g_game_work;

    scratch->angles.vz = 0;
    scratch->angles.vx = -((u16)g->view.camera_rotation.parts.camera_rotation_x);
    scratch->angles.vy = -((u16)g->view.camera_rotation.parts.camera_rotation_y);
    render_projected_sprite_with_depth_bias(position, sprite, call_mode, call_extra);
}

#include "shared/object_node.h"
#include "shared/game_work.h"
/* POLY_G4 packet: four packed color words interleaved with screen points. */
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"

/* Queues four shaded quads fading from each linked rectangle's center color to black at its edges. */
s32 queue_four_shaded_quadrants(MenuFadeRect *rect_arg, ObjectPosition *owner_arg)
{
    MenuFadeRect *rect_data;
    ObjectPosition *owner;
    GpuContext **render_state_ptr;
    s32 quadrant;
    GpuContext *render_state;
    POLY_G4 *packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *next_node;
    u16 center_coord;
    s16 edge_coord;
    s32 packet_word;

    rect_data = rect_arg;
    owner = owner_arg;
    render_state_ptr = (GpuContext **)&g_game_work;
    for (;;) {
        quadrant = 3;
        do {
            render_state = *render_state_ptr;
            packet = render_state->packetCursor;
            render_state->packetCursor = (packet + 1);

            center_coord = rect_data->x;
            packet->x2 = center_coord;
            packet->x0 = center_coord;

            if (quadrant & 1) {
                edge_coord = rect_data->x - rect_data->extent_x;
            } else {
                edge_coord = rect_data->x + rect_data->extent_x;
            }
            packet->x3 = edge_coord;
            packet->x1 = edge_coord;

            center_coord = rect_data->y;
            packet->y1 = center_coord;
            packet->y0 = center_coord;

            if (quadrant & 2) {
                edge_coord = rect_data->y - rect_data->extent_y;
            } else {
                edge_coord = rect_data->y + rect_data->extent_y;
            }
            packet->y3 = edge_coord;
            packet->y2 = edge_coord;

            packet_word = rect_data->color.word;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(u32 *)&packet->red3 = 0;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(u32 *)&packet->red1 = 0;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(u32 *)&packet->red2 = 0;
            /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
            *(u32 *)&packet->red0 = packet_word;
            SetPolyG4(packet);

            quadrant--;
            packet->code |= 2;
            AddPrim(&(*render_state_ptr)->orderTag[GPU_ORDER_DEPTH_BASE] + owner->z.w.i, packet);
        } while (quadrant >= 0);

        render_state = *render_state_ptr;
        mode_packet = render_state->packetCursor;
        render_state->packetCursor = mode_packet + 1;
        packet_word = GetTPage(0, 2, 0, 0);
        SetDrawMode(mode_packet, 0, 0, packet_word & 0xFFFF, 0);
        AddPrim(&(*render_state_ptr)->orderTag[GPU_ORDER_DEPTH_BASE] + owner->z.w.i, mode_packet);

        next_node = ((ObjectNodeHeader *)rect_data)[-1].chain_next;
        rect_data = NODE_BODY(next_node);
        if (next_node == 0) {
            break;
        }
        owner = next_node->position;
    }
    return 0;
}
