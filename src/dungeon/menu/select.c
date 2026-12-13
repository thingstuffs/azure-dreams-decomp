#include "dungeon/actor/actor_page.h"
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
void follow_selection_and_blink_sprite(SelectionBlinkBody *blink, ObjectPosition *position, SpriteFrameState *draw_state) {
    s16 move_ticks;
    s32 target_y;
    s16 ticks_left;
    ObjectPosition *target_pos;
    ObjectNodeHeader *target_node;
    Objects *owner;
    s32 current_y;
    s32 node_index;
    s16 *update_counts;
    s16 blink_ticks;

    owner = blink->owner;
    node_index = owner->unk_26;
    update_counts = selection_animation_counters;
    target_node = owner->extra[node_index];
    current_y = position->x.w.i;
    target_pos = target_node->position;
    target_y = target_pos->x.w.i;
    update_counts[0] = (s16) ((u16) update_counts[0] + 1);
    if ((target_y != current_y) || (target_pos->y.w.i
        != position->y.w.i)) {
        blink->move_ticks = 2;
    }
    move_ticks = blink->move_ticks;
    if (move_ticks != 0) {
        position->x.v = (s32) (position->x.v
            + ((s32) (target_pos->x.v
            - position->x.v) / move_ticks));
        position->y.v = (s32) (position->y.v
            + ((s32) (target_pos->y.v
            - position->y.v) / (s16) blink->move_ticks));
        ticks_left = (u16) blink->move_ticks - 1;
        blink->move_ticks = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            position->x.w.i = (s16) (u16) target_pos->x.w.i;
            position->y.w.i = (s16) (u16) target_pos->y.w.i;
            blink->move_ticks = 0;
        }
    }
    advance_sprite_animation_and_textures(draw_state, target_y, target_pos, position);
    blink_ticks = selection_blink_timer[0];
    if (blink_ticks != 0) {
        selection_blink_timer[0] = blink_ticks - 1;
    }
    if (selection_blink_timer[0] & 1) {
        draw_state->flags = (u16) (draw_state->flags | 0x80);
    } else {
        draw_state->flags = (u16) (draw_state->flags & 0xFF7F);
    }
}

/* Creates the menu selection sprite with its image, normal scale, owner data, and movement and
   blinking callback. */
ObjectNodeHeader *create_selection_blink_sprite(Objects *owner) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0x12);
    if (object != NULL) {
        sprite = object->sprite;
        object->update_callback = (void *)follow_selection_and_blink_sprite;
        select_record_entry_and_value(sprite, &menu_effect_sprite_entries, 0);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.word = 0x2C808080;
        sprite->tpage_abr = 0x20;
        sprite->flags = (u16) (sprite->flags | 0xC);
        ((SelectionBlinkBody *)NODE_BODY(object))->owner = owner;
    }
    return object;
}

/* Animates the direction-selection menu, handles familiar direction changes, and retires its child
   objects. */
void update_selection_menu_animation(Objects *menu_in, ObjectPosition *motion_in, SpriteFrameState *appearance_in) {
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
    ObjectNodeHeader **other_slot;
    ObjectNodeHeader **other_slot_data;
    ObjectNodeHeader **first_slot;
    ObjectPosition *motion;
    ActorRecord *actor;
    ObjectNodeHeader *side_object;
    s32 side_count;
    GameWork *state_base;
    SpriteFrameState *appearance;
    DungeonActorPage *world_page;
    Objects *menu = menu_in;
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
        motion->x.w.i = -0x180;
        motion->y.w.i = -0x20;
        appearance->angle_x = 0x1000U;
        appearance->scale_y = 0x1000U;
        appearance->scale_x = 0x1000U;
        menu->unk_22 = 8;
        menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
                    /* fallthrough */
    case SELECTION_MENU_OPEN:
        side_data = (void *)(menu->unk_22);
        if (((s16)side_data) != 0) {
            motion->x.w.i = (s16) ((u16) motion->x.w.i + ((s32) (-0x80 - motion->x.w.i) / ((s16)side_data)));
            motion->z.w.i = rsin(menu->unk_22 << 5) + 0x400;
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
            motion->x.w.i = -0x80;
            motion->y.w.i = -0x20;
            motion->z.w.i = 0x400;
            appearance->angle_x = 0xD00U;
            appearance->color.c.b = 0x80U;
            appearance->color.c.g = 0x80U;
            appearance->color.c.r = 0x80U;
            menu->unk_22 = 0;
            menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
            case SELECTION_MENU_INPUT:
        }
        if (selection_blink_timer[0] == 0) {
            SpriteFrameState *cell;
            input_angle = resolve_player_input_facing((appearance->angle_z >> 9) & 7,
                &dungeon_actor_ring_anchor->unk_A0.parts.high, 0) & 0xFFFF;
            if ((input_angle != 0xFFF) && ((state_base->pressed_buttons) & 0xF000)) {
                s32 step;
                SpriteFrameState *other_cell;
                s32 side_index;
                s16 *x_step_ptr;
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
                step = step_index * 2;
                side_object = menu->extra[side_index];
                side_data = NODE_BODY(side_object);
                cell = NODE_HEADER(side_data)->sprite;
                {
                    s32 step_value;
                    s32 cell_coord;

                    x_step_ptr = (s16 *)(step + (u8 *)dir_step_x);
                    step_value = (u16)*x_step_ptr;
                    cell_coord = cell->tile_x;
                    base_x = cell_coord + step_value;
                    y_step_ptr = &dir_step_y[step_index];
                    cell_coord = cell->tile_y;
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

                        x_step = (u16)*x_step_ptr;
                        next_y = (u16)*y_step_ptr;
                        x_value = x_step + base_x;
                        target_y = (u16)(y_value + next_y);
                    }
                    first_slot = &menu->extra[0];
                } else {
                    first_slot = &menu->extra[0];
                }
                step = menu->unk_26;
                other_slot = first_slot;
                if (step == 0) {
                    other_slot = &menu->extra[1];
                }
                if (*other_slot != NULL) {
                    other_slot_data = first_slot;
                    if (step == 0) {
                        other_slot_data = &menu->extra[1];
                    }
                    other_cell = (*other_slot_data)->sprite;
                    state = other_cell->tile_x;
                    target_x = x_value & 0xFFFF;
                    if (target_x != state) {
                        x_in_bounds = target_x < 3U;
                    } else {
                        y_value = target_y;
                        if (y_value == other_cell->tile_y) {
                            s32 y_step_value;

                            step = step_index & 0xFFFF;
                            x_value += dir_step_x[step];
                            y_step_value = y_value + (u16)dir_step_y[step];
                            target_y = y_step_value;
                        }
                        x_in_bounds = (x_value & 0xFFFF) < 3U;
                    }
                } else {
                    x_in_bounds = (x_value & 0xFFFF) < 3U;
                }
                if ((x_in_bounds != 0) && (target_y < 3U)) {
                    ((SelectionPreview *)side_data)->move_ticks = 8;
                    cell->tile_x = (u8) x_value;
                    cell->tile_y = (u8) target_y;
                }
            }
            if ((state_base->pressed_buttons) & 0x40) {
                s16 direction;

                play_sound_if_enabled(0x503);
                {
                    s32 side_index;
                    ActorRecord *player;

                    world_page = (DungeonActorPage *)0x800E0000;
                    side_index = menu->unk_26;
                    player = &world_page->player->actor;
                    cell = menu->extra[side_index]->sprite;
                    actor = ((ActorRecord **)&player->unk_AC.address)[side_index];
                    direction = ((u32)get_rounded_facing_and_rounding_flag(1, 1, cell->tile_x, cell->tile_y,
                        &target_y) >> 9) & 7;
                }
                {
                    s32 turned_dir;

                    turned_dir = direction - 2;
                    step_index = menu->unk_26;
                    if ((turned_dir & 7) != GAME_STATE->familiar_direction[(s16)step_index]) {
                        direction = (direction - 2) & 7;
                        GAME_STATE->familiar_direction[(s16)step_index] = direction;
                        actor->approach_direction = (s8) direction;
                        append_packed_action_record(&world_page->player->actor, 0x90, menu->unk_26,
                            direction);
                        selected_side = menu->unk_26;
                        other_dir = &GAME_STATE->familiar_direction[0];
                        if (selected_side == 0) {
                            other_dir = &GAME_STATE->familiar_direction[1];
                        }
                        if (*other_dir == GAME_STATE->familiar_direction[selected_side]) {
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
                ((SelectionPreview *)NODE_BODY(menu->extra[menu->unk_26]))->move_ticks = 1;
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
        for (side_count = 0; (s32) side_count < 2; side_count++) {
            side_object = menu->extra[side_count];
            if ((side_object != NULL) && (((SelectionPreview *)NODE_BODY(side_object))->move_ticks != 0)) {
                return;
            }
        }
        menu->unk_22 = 8;
        motion->velocity_z.w.i = 8U;
        menu->unk_1C = (s16) ((u16) menu->unk_1C + 1);
        /* fallthrough */
    case SELECTION_MENU_CLOSE:
                exit_ticks = menu->unk_22;
                if (exit_ticks != 0) {
                    motion->x.w.i = (s16) ((u16) motion->x.w.i + ((s32) (-0x480 - motion->x.w.i) / exit_ticks));
                    motion->z.w.i = motion->z.w.i + rsin(menu->unk_22 << 5);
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
                    motion->velocity_z.w.i = (u16) ((u16)motion->velocity_z.w.i * 2);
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

                    NODE_HEADER(menu)->flags = (u16) (NODE_HEADER(menu)->flags | NODE_REMOVE);
                    flags_or_page = ((S_8002520C_17 *)side_ptr)->unk_14A0;
                    object_or_state = (s32) menu->main;
                    object_or_flags = flags_or_page | 0x8000;
                    ((S_8002520C_17 *)side_ptr)->unk_14A0 = object_or_flags;
                    if (object_or_state != 0) {
                        ((ObjectNodeHeader *)((void *) object_or_state))->flags =
                            (u16) (((ObjectNodeHeader *)((void *) object_or_state))->flags | 0x8000);
                    }
                    side_count = 0;
                    side_data = side_ptr;
                    side_ptr = (s32 *)menu;
                    do {
                        object_or_flags = (s32) ((S_8002520C_17 *)side_ptr)->unk_0C;
                        if (object_or_flags != 0) {
                            s32 saved_flags;
                            saved_flags = ((SpriteFrameState *)((void *) object_or_flags))->scale_y;
                            object_or_state = ((S_8002520C_19 *)side_data)->unk_14A0;
                            saved_flags |= 0x8000;
                            object_or_state |= 0x8000;
                            ((SpriteFrameState *)((void *) object_or_flags))->scale_y = (u16) saved_flags;
                            ((S_8002520C_19 *)side_data)->unk_14A0 = object_or_state;
                        }
                        side_count += 1;
                        side_ptr += 1;
                    } while (side_count < 2);
                    side_count = (s32) menu->sprite;
                    if (side_count != 0) {
                        flags_or_page = (s32) 0x80080000;
                        object_or_state = ((ObjectNodeHeader *)((void *) side_count))->flags;
                        object_or_flags = ((S_8002520C_21 *)((s32 *) flags_or_page))->unk_14A0;
                        object_or_state |= 0x8000;
                        object_or_flags |= 0x8000;
                        ((ObjectNodeHeader *)((void *) side_count))->flags = (u16) object_or_state;
                        ((S_8002520C_21 *)((s32 *) flags_or_page))->unk_14A0 = object_or_flags;
                    }
                }
            break;
    }
}

/* Fades a directional actor sprite in and out with the selection menu while updating its facing animation. */
void update_directional_object_fade(DirectionalPreview *state_arg, ObjectPosition *buffer, SpriteFrameState *obj)
{
    DirectionalPreview *state;
    u16 update_count;
    s32 fade_ticks;
    u16 render_flags;
    s8 phase;
    u8 fade_in_value;
    u8 fade_in_value_2;
    u8 fade_out_value;
    u8 current_phase;
    s16 unit_scale;
    s16 direction;
    SpriteFrameState *owner;

    update_count = selection_animation_counters[0];
    state = state_arg;
    update_count++;
    selection_animation_counters[0] = update_count;
    phase = state->phase;
    switch (phase) {
    case PREVIEW_FADE_INIT:
        unit_scale = 0x1000;
        buffer->x.w.i = 0;
        buffer->y.w.i = 0;
        buffer->z.w.i = 0;
        obj->scale_y = unit_scale;
        obj->scale_x = unit_scale;
        obj->color.c.b = 0;
        obj->color.c.g = 0;
        obj->color.c.r = 0;
        obj->animation_resource = reference_tile_object.animation_resource;
        obj->flags = reference_tile_object.flags & 0xFFFC;
        obj->frameTable = player_camera_reset_frames;
        obj->flags |= 0x200;
        state->fade_ticks = 8;
        state->phase = state->phase + 1;
                        /* fall through */
    case PREVIEW_FADE_IN:
        fade_ticks = (s32)state->fade_ticks;
        if (fade_ticks != 0) {
            fade_in_value = obj->color.c.b;
            fade_in_value += (0x40 - fade_in_value) / fade_ticks;
            obj->color.c.b = fade_in_value;
            obj->color.c.g = fade_in_value;
            obj->color.c.r = fade_in_value;
        }
        fade_in_value_2 = state->fade_ticks - 1;
        state->fade_ticks = fade_in_value_2;
        if ((s8)fade_in_value_2 <= 0) {
            obj->color.c.b = 0x40;
            obj->color.c.g = 0x40;
            obj->color.c.r = 0x40;
            current_phase = state->phase;
            state->fade_ticks = 0;
            state->phase = current_phase + 1;
        }
                        /* fall through */
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            state->fade_ticks = 8;
            buffer->velocity_z.w.i = 8;
            current_phase = state->phase;
            state->phase = current_phase + 1;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_ticks = (s32)state->fade_ticks;
        if (fade_ticks != 0) {
            fade_out_value = obj->color.c.b;
            fade_out_value += (0 - fade_out_value) / fade_ticks;
            obj->color.c.b = fade_out_value;
            obj->color.c.g = fade_out_value;
            obj->color.c.r = fade_out_value;
        }
        fade_out_value = state->fade_ticks - 1;
        state->fade_ticks = fade_out_value;
        if ((s8)fade_out_value <= 0) {
            current_phase = state->phase;
            state->phase = current_phase + 1;
        }
        break;
    default:
        return;
    }

    owner = NODE_HEADER(state->owner)->sprite;
    direction = ((owner->angle_z + 0x500) >> 9) & 7;
    if (state->direction != direction) {
        state->direction = direction;
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags((struct S_800489F4_Obj *)obj, ((u8 *)obj->frameTable)[direction],
                      obj->frame_index, 2);
    }
    step_actor_animation(obj, 2);
    if (dir_sprite_flag[direction] != 0) {
        render_flags = obj->flags | 1;
    } else {
        render_flags = obj->flags & 0xFFFE;
    }
    obj->flags = render_flags;
    return;
}

/* Moves and fades a familiar preview, draws it with the menu rotation, and dims the unselected familiar. */
void update_preview_monster_fade(SelectionPreview *object_arg, ObjectPosition *position_arg, SpriteFrameState *sprite_arg) {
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
    SelectionPreview *motion;
    SelectionPreview *object;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    SpriteFrameState *appearance;
    GameWork *render_context;
    s32 fade_in_ticks;

    update_count = selection_animation_counters[0];
    motion = object_arg;
    position = position_arg;
    sprite = sprite_arg;
    object = motion;
    selection_animation_counters[0] = update_count + 1;
    render_context = &g_game_work;
    state = object->phase;
    switch (state) {
    case PREVIEW_FADE_INIT:
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0U;
        sprite->color.c.g = 0U;
        sprite->color.c.r = 0U;
        object->fade_ticks = 8;
        object->draw_scale = 0x400;
        direction = (GAME_STATE->familiar_direction[object->slot] + 2) & 7;
        position->x.w.i = direction_x_offsets[direction];
        start_y = direction_y_offsets[direction];
        position->z.w.i = 0;
        position->y.w.i = start_y;
        sprite->tile_x = (u8) (dir_step_x[direction] + 1);
        sprite->tile_y = (u8) (dir_step_y[direction] + 1);
        object->phase = object->phase + 1;
    case PREVIEW_FADE_IN:
        fade_in_ticks = object->fade_ticks;
        if (fade_in_ticks != 0) {
            fade_in_level = sprite->color.c.b;
            next_fade_in = fade_in_level + ((s32) (0x80 - fade_in_level) / fade_in_ticks);
            sprite->color.c.b = next_fade_in;
            sprite->color.c.g = next_fade_in;
            sprite->color.c.r = next_fade_in;
        }
        fade_in_left = object->fade_ticks - 1;
        object->fade_ticks = fade_in_left;
        if ((fade_in_left << 0x18) <= 0) {
            sprite->color.c.b = 0x80U;
            sprite->color.c.g = 0x80U;
            sprite->color.c.r = 0x80U;
            object->fade_ticks = 0U;
            object->phase = object->phase + 1;
        }
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            object->fade_ticks = 8U;
            position->velocity_z.w.i = 8;
            object->phase = object->phase + 1;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_out_ticks = object->fade_ticks;
        if (fade_out_ticks != 0) {
            fade_out_level = sprite->color.c.b;
            next_fade_out = fade_out_level + ((s32) (0 - fade_out_level) / fade_out_ticks);
            sprite->color.c.b = next_fade_out;
            sprite->color.c.g = next_fade_out;
            sprite->color.c.r = next_fade_out;
        }
        fade_out_left = object->fade_ticks - 1;
        object->fade_ticks = fade_out_left;
        if ((fade_out_left << 0x18) <= 0) {
            object->phase = object->phase + 1;
        }
        break;
    default:
        motion->move_ticks = 0;
        return;
    }
    move_ticks = motion->move_ticks;
    if (move_ticks != 0) {
        position->x.v = (s32) (position->x.v + ((s32) ((((sprite->tile_x - 1) << 6)
            - position->x.w.i) << 0x10) / move_ticks));
        position->y.v = (s32) (position->y.v + ((s32) ((((sprite->tile_y - 1) << 6)
            - position->y.w.i) << 0x10) / (s16) motion->move_ticks));
        move_ticks_left = (u16) motion->move_ticks - 1;
        motion->move_ticks = move_ticks_left;
        if ((move_ticks_left << 0x10) <= 0) {
            motion->move_ticks = 0;
        }
    }
    if (object->flags14 & 0x40000) {
        motion->height = -0x20;
    } else {
        motion->height = 0;
    }
    motion->fall_ticks = 0;
    appearance = NODE_HEADER(object->owner)->sprite;
    saved_render_value = ((u16)render_context->view.camera_rotation.parts.viewAngle);
    render_context->view.camera_rotation.parts.viewAngle = appearance->angle_z;
    sprite->flags = (u16) (sprite->flags & 0xFFBF);
    position->x.w.i = (u16) (position->x.w.i + 0x100);
    position->y.w.i = (u16) (position->y.w.i + 0x100);
    if (selection_blink_target[0] == object->slot) {
        draw_scale = ((*selection_blink_timer) << 9) + 0x400;
        object->draw_scale = draw_scale;
    } else {
        object->draw_scale = 0x400;
    }
    object->draw(motion, position, sprite, motion);
    position->x.w.i = (u16) (position->x.w.i - 0x100);
    position->y.w.i = (u16) (position->y.w.i - 0x100);
    render_context->view.camera_rotation.parts.viewAngle = saved_render_value;
    object->ground_height = 0;
    red = appearance->color.c.r;
    if (object->slot != object->owner->unk_26) {
        red = red >> 1;
    }
    sprite->color.c.r = red;
    green = appearance->color.c.g;
    if (object->slot != object->owner->unk_26) {
        green = green >> 1;
    }
    sprite->color.c.g = green;
    blue = appearance->color.c.b;
    if (object->slot != object->owner->unk_26) {
        blue = blue >> 1;
    }
    sprite->color.c.b = blue;
    return;
}

/* Restores the previous menu entry's directional tile offsets and updates the selection index in both
   linked states. */
void switch_selected_preview(ObjectNodeHeader *object, s16 new_index) {
    s16 old_index;
    s32 entry_index;
    s32 direction;
    SpriteFrameState *entry_offsets;
    Objects *linked_state;
    SelectionController *index_state;
    Objects *entries;

    index_state = NODE_BODY(object);
    old_index = index_state->selected;
    if (old_index != new_index) {
        entries = index_state->menu;
        if (entries != NULL) {
            ((SelectionPreview *)NODE_BODY(entries->extra[old_index]))->move_ticks = 4;
            entry_index = index_state->selected;
            entry_offsets = index_state->menu->extra[entry_index]->sprite;
            direction = (GAME_STATE->familiar_direction[entry_index] + 2) & 7;
            entry_offsets->tile_x = dir_step_x[direction] + 1;
            entry_offsets->tile_y = dir_step_y[direction] + 1;
        }
        index_state->selected = new_index;
        linked_state = index_state->menu;
        if (linked_state != NULL) {
            linked_state->unk_26 = new_index;
        }
    }
}

/* Creates familiar direction-preview objects, or closes the menu and waits for its children to stop
   updating. */
void update_selection_menu_controller(SelectionController *owner)
{
    u32 state;
    s32 stop_state;
    s32 source_slot;
    ObjectNodeHeader *node;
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
    ObjectNodeHeader *other;
    Objects *child;
    s32 mode;
    S_80026190_15 *flag_page;
    GameWork *status;
    ActorRecord *source;
    SpriteFrameState *parent;
    Objects *main_child;
    MenuFadeRect *aux_child;
    ObjectNodeHeader *child_object;
    Objects *alloc_container;
    Objects *setup_container;
    s32 mask_work;
    Objects *spawn_container;
    ObjectNodeHeader *spawn_child;
    ObjectNodeHeader *spawn_resource;
    MonsterFactory factory;
    S_80026190_17 *entity;
    void *entity_arg;
    DirectionalPreview *directional;

    status = &g_game_work;
    state = owner->state;
    stop_state = 2;
    if (state == stop_state) {
        if ((*selection_animation_counters) == 0) {
            NODE_HEADER(owner)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        selection_animation_counters[0] = 0;
        return;
    }

    if (status->buttons & 0x20) {
        main_child = owner->menu;
        if (main_child != NULL) {
            main_child->unk_1C = SELECTION_MENU_WAIT_CHILDREN;
        }
        aux_child = owner->shade;
        if (aux_child != NULL) {
            aux_child->state = SELECTION_SHADE_OUT_INIT;
        }
        selection_menu_closing = 1;
        owner->state = stop_state;
        selection_animation_counters[0] = 0;
        enqueue_script_message_command();
        return;
    }

    if (state != 0) {
        return;
    }

    node = allocate_flagged_object_node(0x12);
    if (node == NULL) {
        return;
    }
    node->update_callback = update_selection_menu_animation;
    child = NODE_BODY(node);
    owner->menu = child;
    child->unk_26 = owner->selected;

    child_object = allocate_flagged_object_node(0x112);
    child->main = child_object;
    if (child_object == NULL) {
        alloc_container = owner->menu;
        alloc_bits = NODE_HEADER(alloc_container)->flags;
        (NODE_HEADER(alloc_container)->flags) = alloc_bits | 0x8000;
        alloc_flags = object_flag_block.flags;
        owner->menu = NULL;
        alloc_flags |= 0x8000;
        object_flag_block.flags = alloc_flags;
        return;
    }

    node = child_object;
    node->update_callback = update_directional_object_fade;
    directional = NODE_BODY(node);
    directional->owner = owner->menu;
    if ((child->sprite = create_selection_blink_sprite(child)) == NULL) {
        setup_container = owner->menu;
        owner_bits = NODE_HEADER(setup_container)->flags;
        NODE_HEADER(setup_container)->flags = owner_bits | 0x8000;
        owner->menu = NULL;
        mask_work = (s32)(child->main);
        cleanup_flags = object_flag_block.flags;
        child_bits = ((ObjectNodeHeader *)mask_work)->flags;
        cleanup_flags |= 0x8000;
        object_flag_block.flags = cleanup_flags;
        ((ObjectNodeHeader *)mask_work)->flags = child_bits | 0x8000;
        child->main = NULL;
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
            spawn_container = owner->menu;
            NODE_HEADER(spawn_container)->flags |= NODE_REMOVE;
            owner->menu = NULL;

            spawn_child = child->main;
            spawn_child->flags |= 0x8000;
            child->main = NULL;

            spawn_resource = child->sprite;
            spawn_resource->flags |= 0x8000;

            parent_value = flag_page->unk_14A0.s;
            other = child->extra[0];
            child->sprite = NULL;
            flags_mask = parent_value | 0x8000;
            flag_page->unk_14A0.u = flags_mask;
            if (other != NULL) {
                spawn_bits = other->flags;
                flag_page->unk_14A0.s = flags_mask;
                other->flags = spawn_bits | 0x8000;
                child->extra[0] = NULL;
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

        node = NODE_HEADER(entity);
        object_or_kind = (s32)entity - 0x20;
        child->extra[source_slot] = node;
        entity->unk_5C = (unsigned long)((ObjectNodeHeader *)((void *)object_or_kind))->update_callback | 0x80000000;
        entity->unk_58 = owner->menu;
        entity->unk_6A = source_slot;
        unlink_node(node);
        retire_tracked_effect_by_id(node);
        update_map_cell_flags_with_item_limit(parent->tile_x, parent->tile_y, 0x300);
        entity->unk_87 = 0xFF;
        node->update_callback = update_preview_monster_fade;
    }
    }

    node = allocate_flagged_object_node(0x212);
    if (node != NULL) {
        node->update_callback = update_selection_menu_shade;
        owner->shade = NODE_BODY(node);
    }
    owner->state++;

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
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    default:
        return;
    }
}

/* Creates a selection menu controller, sets the initial value, and starts its message mode and script. */
void *create_selection_menu_controller(s16 initialValue) {
    ObjectNodeHeader *object;
    SelectionController *body;

    selection_menu_closing = 0;
    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = update_selection_menu_controller;
        body = NODE_BODY(object);
        body->selected = initialValue;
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
    s16 saved_rotation_offset[4];
    SVECTOR *materials;
    s32 col;
    s32 row;
    s32 cell_index;
    MapGrid *geometry;
    Vert *vertices;
    GameWork *render_state;
    MenuMeshCell *cells;
    Scratch *scratch;
    GpuContext *draw_buffer;
    GpuContext *active_buffer;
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

    geometry = (MapGrid *)scene_geometry;
    vertices = geometry->vertices;
    materials = (SVECTOR *)geometry->surface_planes;
    PushMatrix();
    {
        /* UNION: The initialized cell_y local supplies the row offset for the projected vertices. */
        union { s32 value; } cell_y = {0};
        cell_y.value = -0x60;
        scratch = (Scratch *)0x1F800000;
        scratch->view_w = render_params->width;
        scratch->view_h = render_params->height;
        scratch->view_mid = (s32) (render_params->width + render_params->height) >> 1;
        render_state = &g_game_work;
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
        scratch->ot = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
        prim = draw_buffer->packetCursor;
        scratch->vertices[0].xy = 0;
        scratch->vertices[0].z = 0;
        scratch->depth_base = RotTransPers(&scratch->vertices[0].xy, &scratch->projected_origin, &scratch->out0, &scratch->out1) - 0x27;
        row = 0;
        cell_index = 0;
        do {
            /* UNION: The initialized mesh_index local selects the face list for this cell. */
            union { u32 value; } mesh_index = {0};
            /* UNION: The initialized packed0 local combines the first vertex coordinates. */
            union { u32 value; } packed0 = {0};
            /* UNION: The initialized x1 local holds the second vertex X coordinate. */
            union { u32 value; } x1 = {0};
            /* UNION: The initialized packed1 local combines the second vertex coordinates. */
            union { u32 value; } packed1 = {0};
            /* UNION: The initialized vert0_addr local locates the first vertex. */
            union { u32 value; } vert0_addr = {0};
            /* UNION: The initialized vert1_addr local locates the second vertex. */
            union { u32 value; } vert1_addr = {0};
            /* UNION: The initialized vert2_addr local locates the third vertex. */
            union { u32 value; } vert2_addr = {0};
            /* UNION: The initialized vert2_ref local holds the third index and then its vertex address. */
            union { u32 value; } vert2_ref = {0};
            /* UNION: The initialized vert3_addr local locates the fourth vertex. */
            union { u32 value; } vert3_addr = {0};
            /* UNION: The initialized index1 local selects the second vertex for its height. */
            union { u32 value; } index1 = {0};
            /* UNION: The initialized index1_xy local selects the second vertex for its coordinates. */
            union { u32 value; } index1_xy = {0};
            /* UNION: The initialized index2 local selects the third vertex for its height. */
            union { u32 value; } index2 = {0};
            /* UNION: The initialized index3 local selects the fourth vertex for its height. */
            union { u32 value; } index3 = {0};
            /* UNION: The initialized y0_high local positions the first vertex Y in the upper half. */
            union { u32 value; } y0_high = {0};
            /* UNION: The initialized facing local holds the orientation test for this face. */
            union { s32 value; } facing = {0};
            cell_x = -0x60;
            col = 0;
            do {
                mesh_index.value = menu_mesh_cells[cell_index].idx;
                if (mesh_index.value != 0) {
                    face = (Face *)geometry->cell_faces[mesh_index.value];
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
                                NormalColorCol(&materials[face->tex], (CVECTOR *)&render_state->view.tint, (CVECTOR *)&prim->r0);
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
                                AddPrim(scratch->ot + scratch->depth, prim);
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
        active_buffer->packetCursor = prim;
        saved_rotation[0] = render_state->view.camera_rotation.parts.camera_rotation_x;
        saved_rotation[1] = render_state->view.camera_rotation.parts.camera_rotation_y;
        saved_rotation[2] = render_state->view.camera_rotation.parts.viewAngle;
        saved_rotation_offset[0] = render_state->view.view_rotation_offset.view_rotation_offset_x;
        saved_rotation_offset[1] = render_state->view.view_rotation_offset.view_rotation_offset_y;
        saved_rotation_offset[2] = render_state->view.view_rotation_offset.view_rotation_offset_z;
        render_state->view.view_rotation_offset.view_rotation_offset_x = 0;
        render_state->view.view_rotation_offset.view_rotation_offset_y = 0;
        render_state->view.view_rotation_offset.view_rotation_offset_z = 0;
        render_state->view.camera_rotation.parts.camera_rotation_x = render_params->rotation[0];
        render_state->view.camera_rotation.parts.camera_rotation_y = render_params->rotation[1];
        render_state->view.camera_rotation.parts.viewAngle = render_params->rotation[2];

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
        render_state->view.view_rotation_offset.view_rotation_offset_x = saved_rotation_offset[0];
        render_state->view.view_rotation_offset.view_rotation_offset_y = saved_rotation_offset[1];
        render_state->view.view_rotation_offset.view_rotation_offset_z = saved_rotation_offset[2];
        render_state->view.camera_rotation.parts.camera_rotation_x = saved_rotation[0];
        render_state->view.camera_rotation.parts.camera_rotation_y = saved_rotation[1];
        render_state->view.camera_rotation.parts.viewAngle = saved_rotation[2];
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
    render_state_ptr = &g_game_work.draw_buffer;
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
