#include "dungeon/actor/actor_page.h"
#include "shared/object_node_flags.h"
#include "shared/game_state.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/graphics/lit_mesh.h"
#include "shared/object_links.h"
#include "shared/gpu_packets.h"
#include "engine/entity.h"
/* The familiar formation menu: shows the player and the familiars on a three by three piece of terrain, where each
 * familiar's place is chosen. */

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
#include "shared/pad_state.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/menu/familiar_formation_menu.h"
#include "dungeon/item.h"
#include "slus/animation_tick_data.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/motion.h"
#include "town/map/surface_queries.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "sdk/libgpu_types.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_floor.h"
#include "shared/monster_ids.h"
#include "sdk/libgpu_packets.h"
#include "shared/actor_status_ids.h"
#include "dungeon/menu_cache.h"

#define FORMATION_SLOT_COUNT 2

/* Eases the selection sprite toward the selected entry, advances its animation, and toggles visibility
   while blinking. */
void follow_selection_and_blink_sprite(SelectionBlinkBody *blink, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 move_ticks;
    ObjectPosition *target_pos;
    ObjectNodeHeader *target_node;
    Objects *owner;
    s32 node_index;
    s16 *update_counts;
    s16 blink_ticks;

    owner = blink->owner;
    node_index = owner->selected_slot;
    update_counts = selection_animation_counters;
    target_node = owner->familiar_previews[node_index];
    target_pos = target_node->position;
    update_counts[0]++;
    if ((target_pos->x.w.i != position->x.w.i) || (target_pos->y.w.i != position->y.w.i)) {
        blink->move_ticks = 2;
    }
    move_ticks = blink->move_ticks;
    if (move_ticks != 0) {
        position->x.v += (target_pos->x.v - position->x.v) / move_ticks;
        position->y.v += (target_pos->y.v - position->y.v) / blink->move_ticks;
        blink->move_ticks--;
        if (blink->move_ticks <= 0) {
            position->x.w.i = target_pos->x.w.i;
            position->y.w.i = target_pos->y.w.i;
            blink->move_ticks = 0;
        }
    }
    advance_sprite_animation_and_textures(sprite);
    blink_ticks = selection_blink_timer[0];
    if (blink_ticks != 0) {
        selection_blink_timer[0] = blink_ticks - 1;
    }
    if (selection_blink_timer[0] & 1) {
        sprite->flags |= SPRITE_HIDDEN;
    } else {
        sprite->flags &= ~SPRITE_HIDDEN;
    }
}

/* Creates the menu selection sprite with its image, normal scale, owner data, and movement and
   blinking callback. */
ObjectNodeHeader *create_selection_blink_sprite(Objects *owner) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    SelectionBlinkBody *blink;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        sprite = object->sprite;
        object->update_callback = follow_selection_and_blink_sprite;
        select_record_entry_and_value(sprite, &menu_effect_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.word = COLOR_NEUTRAL_FT4;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        blink = NODE_BODY(object);
        blink->owner = owner;
    }
    return object;
}

/* Geometry of the formation preview grid centered on the player. */
enum FormationGrid {
    /* Offset each axis from the player tile when mapping directions to grid positions and back */
    FORMATION_CENTER_COORD = 1,
    FORMATION_GRID_SIDE = 3, /* Bound both axes when moving familiars and drawing the grid */
    FORMATION_CENTER_CELL = 4, /* Apply the player depth bias to the middle cell of the row-major mesh */
};

/* Animates the direction-selection menu, handles familiar direction changes, and retires its child
   objects. */
void update_familiar_formation_menu(Objects *menu, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    ActorRecord *player;
    ActorRecord *familiar;
    ObjectNodeHeader *preview_node;
    SelectionPreview *preview;
    SpriteFrameState *preview_sprite;
    SpriteFrameState *other_sprite;
    s32 i;
    u32 input_facing;
    u32 selected_slot;
    u16 direction;
    s16 approach_direction;
    u16 x;
    u16 y;
    u8 shade;

    selection_animation_counters[0]++;
    switch (menu->state) {
    case SELECTION_MENU_INIT:
        register_node(NODE_HEADER(menu), draw_three_by_three_terrain_grid);
        position->x.w.i = -384;
        position->y.w.i = -32;
        sprite->angle_x = ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = ONE;
        menu->move_ticks_left = 8;
        menu->state++;
        /* fallthrough */
    case SELECTION_MENU_OPEN:
        if (menu->move_ticks_left != 0) {
            position->x.w.i += (-128 - position->x.w.i) / menu->move_ticks_left;
            position->z.w.i = rsin(menu->move_ticks_left << 5) + 1024;
            sprite->angle_x += (0xD00 - sprite->angle_x) / menu->move_ticks_left;
            shade = sprite->color.c.b + (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) / menu->move_ticks_left;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        }
        if (--menu->move_ticks_left <= 0) {
            position->x.w.i = -128;
            position->y.w.i = -32;
            position->z.w.i = 1024;
            sprite->angle_x = 0xD00;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            menu->move_ticks_left = 0;
            menu->state++;
        }
        /* fallthrough */
    case SELECTION_MENU_INPUT:
        if (selection_blink_timer[0] == 0) {
            input_facing =
                resolve_player_input_facing((sprite->angle_z >> DIRECTION_SHIFT) & DIRECTION_MASK,
                                            &dungeon_player_actor->actor.action_work.player.input_flags, NULL);
            if (input_facing != NO_INPUT_ANGLE && (game_work->controller.pressed & PAD_DIRECTIONS)) {
                input_facing >>= DIRECTION_SHIFT;
                direction = input_facing & DIRECTION_MASK;
                preview = NODE_BODY(menu->familiar_previews[menu->selected_slot]);
                preview_sprite = NODE_HEADER(preview)->sprite;
                x = preview_sprite->tile_x + dir_step_x[direction];
                y = preview_sprite->tile_y + dir_step_y[direction];
                if (x == FORMATION_CENTER_COORD && y == FORMATION_CENTER_COORD) {
                    x += dir_step_x[direction];
                    y += dir_step_y[direction];
                }
                if (menu->familiar_previews[menu->selected_slot == MENU_ACTOR_R2_FAMILIAR ? MENU_ACTOR_L2_FAMILIAR
                                                                                          : MENU_ACTOR_R2_FAMILIAR] !=
                    NULL) {
                    other_sprite =
                        menu->familiar_previews[menu->selected_slot == MENU_ACTOR_R2_FAMILIAR ? MENU_ACTOR_L2_FAMILIAR
                                                                                              : MENU_ACTOR_R2_FAMILIAR]
                            ->sprite;
                    if (x == other_sprite->tile_x && y == other_sprite->tile_y) {
                        x += dir_step_x[direction];
                        y += dir_step_y[direction];
                    }
                }
                if (x < FORMATION_GRID_SIDE && y < FORMATION_GRID_SIDE) {
                    preview->move_ticks = 8;
                    preview_sprite->tile_x = x;
                    preview_sprite->tile_y = y;
                }
            }
            if (game_work->controller.pressed & PAD_CROSS) {
                play_sound_if_enabled(AUDIO_MENU_CONFIRM);
                player = &dungeon_player_actor->actor;
                selected_slot = menu->selected_slot;
                preview_sprite = menu->familiar_previews[selected_slot]->sprite;
                familiar = player->tail.player.familiars[selected_slot];
                direction = get_rounded_facing_and_rounding_flag(FORMATION_CENTER_COORD, FORMATION_CENTER_COORD,
                                                                 preview_sprite->tile_x, preview_sprite->tile_y, &y);
                approach_direction = (direction >> DIRECTION_SHIFT) & DIRECTION_MASK;
                if (((approach_direction - DIRECTION_QUARTER_TURN) & DIRECTION_MASK) !=
                    GAME_STATE->familiar_direction[menu->selected_slot]) {
                    approach_direction = (approach_direction - DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
                    GAME_STATE->familiar_direction[menu->selected_slot] = approach_direction;
                    familiar->creature.approach_direction = approach_direction;
                    append_packed_action_record(&dungeon_player_actor->actor, LOG_ACTION_FAMILIAR_FORMATION,
                                                menu->selected_slot, approach_direction);
                    if (GAME_STATE->familiar_direction[menu->selected_slot == MENU_ACTOR_R2_FAMILIAR
                                                           ? MENU_ACTOR_L2_FAMILIAR
                                                           : MENU_ACTOR_R2_FAMILIAR] ==
                        GAME_STATE->familiar_direction[menu->selected_slot]) {
                        GAME_STATE->familiar_direction[menu->selected_slot == MENU_ACTOR_R2_FAMILIAR
                                                           ? MENU_ACTOR_L2_FAMILIAR
                                                           : MENU_ACTOR_R2_FAMILIAR]++;
                        GAME_STATE->familiar_direction[menu->selected_slot == MENU_ACTOR_R2_FAMILIAR
                                                           ? MENU_ACTOR_L2_FAMILIAR
                                                           : MENU_ACTOR_R2_FAMILIAR] &= DIRECTION_MASK;
                    }
                }
                if (last_frame_ticks != 0) {
                    selection_blink_target[0] = menu->selected_slot;
                    selection_blink_timer[0] = 32 / last_frame_ticks;
                }
                preview = NODE_BODY(menu->familiar_previews[menu->selected_slot]);
                preview->move_ticks = 1;
            }
            if (game_work->controller.pressed & PAD_R1) {
                menu->requested_angle_z -= ANGLE_STEP;
            }
            if (game_work->controller.pressed & PAD_L1) {
                menu->requested_angle_z += ANGLE_STEP;
            }
        }
        if (menu->target_angle_z != menu->requested_angle_z) {
            menu->target_angle_z = menu->requested_angle_z;
            menu->turn_ticks_left = 8;
        }
        if (menu->turn_ticks_left != 0) {
            sprite->angle_z += (menu->target_angle_z - (s16)sprite->angle_z) / menu->turn_ticks_left;
            if (--menu->turn_ticks_left <= 0) {
                sprite->angle_z = menu->target_angle_z;
                menu->turn_ticks_left = 0;
                sprite->angle_z &= ANGLE_MASK;
                menu->target_angle_z &= ANGLE_MASK;
                menu->requested_angle_z &= ANGLE_MASK;
            }
        }
        break;
    case SELECTION_MENU_WAIT_CHILDREN:
        for (i = 0; i < FORMATION_SLOT_COUNT; i++) {
            preview_node = menu->familiar_previews[i];
            if (preview_node != NULL) {
                preview = NODE_BODY(preview_node);
                if (preview->move_ticks != 0) {
                    return;
                }
            }
        }
        menu->move_ticks_left = 8;
        position->velocity_z.w.i = 8;
        menu->state++;
        /* fallthrough */
    case SELECTION_MENU_CLOSE:
        if (menu->move_ticks_left != 0) {
            position->x.w.i += (-1152 - position->x.w.i) / menu->move_ticks_left;
            position->z.w.i += rsin(menu->move_ticks_left << 5);
            sprite->angle_x += (ANGLE_FULL_TURN - sprite->angle_x) / menu->move_ticks_left;
            shade = sprite->color.c.b + (0 - sprite->color.c.b) / menu->move_ticks_left;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
            sprite->scale_x += (0x200 - sprite->scale_x) / menu->move_ticks_left;
            sprite->scale_y += (0x200 - sprite->scale_y) / menu->move_ticks_left;
            position->velocity_z.w.i = (u16)position->velocity_z.w.i * 2;
        }
        if (--menu->move_ticks_left <= 0) {
            NODE_HEADER(menu)->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            if (menu->player_preview != NULL) {
                menu->player_preview->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
            }
            for (i = 0; i < FORMATION_SLOT_COUNT; i++) {
                if (menu->familiar_previews[i] != NULL) {
                    menu->familiar_previews[i]->flags |= NODE_REMOVE;
                    object_removal_flags |= OBJECT_REMOVE_PENDING;
                }
            }
            if (menu->blink_cursor != NULL) {
                menu->blink_cursor->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
            }
        }
        break;
    }
}

/* Fades a directional actor sprite in and out with the selection menu while updating its facing animation. */
void update_directional_object_fade(DirectionalPreview *preview_arg, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    DirectionalPreview *preview;
    u16 update_count;
    s32 fade_ticks;
    u16 render_flags;
    u8 fade_in_value;
    u8 fade_out_value;
    s16 direction;
    u8 *frames;

    update_count = selection_animation_counters[0];
    preview = preview_arg;
    update_count++;
    selection_animation_counters[0] = update_count;
    switch (preview->phase) {
    case PREVIEW_FADE_INIT:
        position->x.w.i = 0;
        position->y.w.i = 0;
        position->z.w.i = 0;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        sprite->animation_resource = reference_tile_object.animation_resource;
        sprite->flags = reference_tile_object.flags & (~(SPRITE_FLIP_X | SPRITE_FLIP_Y));
        sprite->frameTable = player_idle_direction_frames;
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        preview->fade_ticks = 8;
        preview->phase++;
                        /* fall through */
    case PREVIEW_FADE_IN:
        fade_ticks = preview->fade_ticks;
        if (fade_ticks != 0) {
            fade_in_value = sprite->color.c.b;
            fade_in_value += (0x40 - fade_in_value) / fade_ticks;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_in_value;
        }
        preview->fade_ticks--;
        if (preview->fade_ticks <= 0) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
            preview->fade_ticks = 0;
            preview->phase++;
        }
                        /* fall through */
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            preview->fade_ticks = 8;
            position->velocity_z.w.i = 8;
            preview->phase++;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_ticks = preview->fade_ticks;
        if (fade_ticks != 0) {
            fade_out_value = sprite->color.c.b;
            fade_out_value += (0 - fade_out_value) / fade_ticks;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_out_value;
        }
        preview->fade_ticks--;
        if (preview->fade_ticks <= 0) {
            preview->phase++;
        }
        break;
    default:
        return;
    }

    direction = (((NODE_HEADER(preview->owner)->sprite)->angle_z + 0x500) >> DIRECTION_SHIFT) & DIRECTION_MASK;
    if (preview->direction != direction) {
        preview->direction = direction;
        frames = sprite->frameTable;
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
            sprite, frames[direction], sprite->frame_index, 2);
    }
    step_actor_animation(sprite, 2);
    if (dir_sprite_flag[direction] != 0) {
        render_flags = sprite->flags | SPRITE_FLIP_X;
    } else {
        render_flags = sprite->flags & ~SPRITE_FLIP_X;
    }
    sprite->flags = render_flags;
}

/* Fades a familiar preview in and out and moves it, runs the familiar's own update at the menu's angle, and tints it
 * at half strength if unselected. */
void update_preview_monster_fade(SelectionPreview *preview_arg, ObjectPosition *position_arg,
                                 SpriteFrameState *sprite_arg) {
    s16 move_ticks;
    s32 start_y;
    s32 facing;
    s32 direction;
    s8 fade_out_ticks;
    u16 saved_view_angle;
    u16 update_count;
    u8 fade_out_level;
    u8 next_fade_out;
    u8 fade_in_level;
    u8 next_fade_in;
    s32 red;
    s32 green;
    s32 blue;
    SelectionPreview *preview_alias;
    SelectionPreview *preview;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    SpriteFrameState *menu_sprite;
    GameWork *game_work;
    s32 fade_in_ticks;

    update_count = selection_animation_counters[0];
    preview_alias = preview_arg;
    position = position_arg;
    sprite = sprite_arg;
    preview = preview_alias;
    selection_animation_counters[0] = update_count + 1;
    game_work = &g_game_work;
    switch (preview->phase) {
    case PREVIEW_FADE_INIT:
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        preview->fade_ticks = 8;
        preview->facing = ANGLE_QUARTER_TURN;
        direction = (GAME_STATE->familiar_direction[preview->slot] + DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
        position->x.w.i = direction_x_offsets[direction];
        start_y = direction_y_offsets[direction];
        position->z.w.i = 0;
        position->y.w.i = start_y;
        sprite->tile_x = dir_step_x[direction] + FORMATION_CENTER_COORD;
        sprite->tile_y = dir_step_y[direction] + FORMATION_CENTER_COORD;
        preview->phase++;
    /* fallthrough */
    case PREVIEW_FADE_IN:
        fade_in_ticks = preview->fade_ticks;
        if (fade_in_ticks != 0) {
            fade_in_level = sprite->color.c.b;
            next_fade_in = fade_in_level + ((COLOR_NEUTRAL_LEVEL - fade_in_level) / fade_in_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_fade_in;
        }
        preview->fade_ticks--;
        if (preview->fade_ticks <= 0) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            preview->fade_ticks = 0;
            preview->phase++;
        }
    /* fallthrough */
    case PREVIEW_FADE_HOLD:
        if (selection_menu_closing != 0) {
            preview->fade_ticks = 8;
            position->velocity_z.w.i = 8;
            preview->phase++;
        }
        break;
    case PREVIEW_FADE_OUT:
        fade_out_ticks = preview->fade_ticks;
        if (fade_out_ticks != 0) {
            fade_out_level = sprite->color.c.b;
            next_fade_out = fade_out_level + ((0 - fade_out_level) / fade_out_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_fade_out;
        }
        preview->fade_ticks--;
        if (preview->fade_ticks <= 0) {
            preview->phase++;
        }
        break;
    default:
        preview_alias->move_ticks = 0;
        return;
    }
    move_ticks = preview_alias->move_ticks;
    if (move_ticks != 0) {
        position->x.v += ((((sprite->tile_x - FORMATION_CENTER_COORD) << TILE_SHIFT) - position->x.w.i) << 16) /
                         move_ticks;
        position->y.v +=
            ((((sprite->tile_y - FORMATION_CENTER_COORD) << TILE_SHIFT) - position->y.w.i) << 16) /
            preview_alias->move_ticks;
        preview_alias->move_ticks--;
        if (preview_alias->move_ticks <= 0) {
            preview_alias->move_ticks = 0;
        }
    }
    if (preview->property_flags & ACTOR_CAN_HOVER) {
        preview_alias->height_offset = HOVER_HEIGHT;
    } else {
        preview_alias->height_offset = 0;
    }
    preview_alias->fall_ticks = 0;
    menu_sprite = NODE_HEADER(preview->owner)->sprite;
    saved_view_angle = game_work->view.camera_rotation.parts.viewAngle;
    game_work->view.camera_rotation.parts.viewAngle = menu_sprite->angle_z;
    sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
    position->x.w.i += 256;
    position->y.w.i += 256;
    if (selection_blink_target[0] == preview->slot) {
        facing = ((*selection_blink_timer) << DIRECTION_SHIFT) + ANGLE_QUARTER_TURN;
        preview->facing = facing;
    } else {
        preview->facing = ANGLE_QUARTER_TURN;
    }
    preview->saved_update(preview_alias, position, sprite, preview_alias);
    position->x.w.i -= 256;
    position->y.w.i -= 256;
    game_work->view.camera_rotation.parts.viewAngle = saved_view_angle;
    preview->ground_height = 0;
    red = menu_sprite->color.c.r;
    if (preview->slot != preview->owner->selected_slot) {
        red >>= 1;
    }
    sprite->color.c.r = red;
    green = menu_sprite->color.c.g;
    if (preview->slot != preview->owner->selected_slot) {
        green >>= 1;
    }
    sprite->color.c.g = green;
    blue = menu_sprite->color.c.b;
    if (preview->slot != preview->owner->selected_slot) {
        blue >>= 1;
    }
    sprite->color.c.b = blue;
}

/* Restores the previous menu entry's directional tile offsets and updates the selection index in both
   linked states. */
void switch_selected_preview(ObjectNodeHeader *object, s16 new_index) {
    s16 old_index;
    SelectionPreview *preview;
    s32 entry_index;
    s32 direction;
    SpriteFrameState *sprite;
    Objects *menu_alias;
    SelectionController *controller;
    Objects *menu;

    controller = NODE_BODY(object);
    old_index = controller->selected;
    if (old_index != new_index) {
        menu = controller->menu;
        if (menu != NULL) {
            preview = NODE_BODY(menu->familiar_previews[old_index]);
            preview->move_ticks = 4;
            entry_index = controller->selected;
            sprite = controller->menu->familiar_previews[entry_index]->sprite;
            direction = (GAME_STATE->familiar_direction[entry_index] + DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
            sprite->tile_x = dir_step_x[direction] + FORMATION_CENTER_COORD;
            sprite->tile_y = dir_step_y[direction] + FORMATION_CENTER_COORD;
        }
        controller->selected = new_index;
        menu_alias = controller->menu;
        if (menu_alias != NULL) {
            menu_alias->selected_slot = new_index;
        }
    }
}

/* Values of SelectionController.state. */
enum FormationControllerState {
    FORMATION_CREATE = 0, /* The controller builds the formation menu, cursor, familiar previews and shade */
    FORMATION_ACTIVE = 1, /* The menu stays active until the player holds Circle to close it */
    FORMATION_WAIT_FOR_QUIET = 2, /* Wait for a tick without child updates, then mark the controller for removal */
};

/* Creates familiar direction-preview objects, or closes the menu and waits for its children to stop
   updating. */
void update_selection_menu_controller(SelectionController *controller) {
    GameWork *game_work = &g_game_work;
    ObjectNodeHeader *node;
    Objects *menu;
    DirectionalPreview *player_preview;
    SelectionPreview *preview;
    ActorRecord *source;
    ActorRecord *preview_actor;
    SpriteFrameState *sprite;
    MonsterFactory factory;
    s16 species;
    s32 slot;
    s32 i;

    if (controller->state == FORMATION_WAIT_FOR_QUIET) {
        if (selection_animation_counters[0] == 0) {
            NODE_MARK_REMOVE(controller);
        }
        selection_animation_counters[0] = 0;
        return;
    }

    if (game_work->controller.held & PAD_CIRCLE) {
        if (controller->menu != NULL) {
            controller->menu->state = SELECTION_MENU_WAIT_CHILDREN;
        }
        if (controller->shade != NULL) {
            controller->shade->state = SELECTION_SHADE_OUT_INIT;
        }
        selection_menu_closing = 1;
        controller->state = FORMATION_WAIT_FOR_QUIET;
        selection_animation_counters[0] = 0;
        enqueue_script_message_command();
        return;
    }

    if (controller->state != FORMATION_CREATE) {
        return;
    }

    node = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (node == NULL) {
        return;
    }
    node->update_callback = update_familiar_formation_menu;
    menu = NODE_BODY(node);
    controller->menu = menu;
    menu->selected_slot = controller->selected;

    menu->player_preview = alloc_flagged_object_node(NODE_WITH_ANIMATION);
    if (menu->player_preview == NULL) {
        s32 global_flags;

        NODE_HEADER(controller->menu)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        controller->menu = NULL;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        return;
    }
    node = menu->player_preview;
    node->update_callback = update_directional_object_fade;
    player_preview = NODE_BODY(node);
    player_preview->owner = controller->menu;

    menu->blink_cursor = create_selection_blink_sprite(menu);
    if (menu->blink_cursor == NULL) {
        NODE_HEADER(controller->menu)->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        controller->menu = NULL;
        menu->player_preview->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        menu->player_preview = NULL;
        return;
    }

    for (slot = 0; slot < FORMATION_SLOT_COUNT; slot++) {
        source = dungeon_player_actor->actor.tail.player.familiars[slot];
        if (source == NULL) {
            continue;
        }
        species = MONSTER_MANOEVA;
        if (!(source->creature.property_flags & ACTOR_STAND_IN)) {
            species = source->creature.species;
        }
        if (source->creature.species == MONSTER_FROG) {
            species = (u16)source->tail.scratch.frog.saved_species;
        }
        set_troll_spawn_variant_code(source);
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT && species == MONSTER_KEWNE) {
            species = MONSTER_KEWNE_FIRST_VISIT;
        }

        factory = load_monster_code_module(species, find_or_retain_sprite_resource_slot(species, MONSTER_SLOT_FAMILIAR),
                                           MONSTER_MODULE_WAIT);
        drain_cd_command_queue();
        preview_actor = factory(MONSTER_SPAWN_FAMILIAR, 0, 0, source->creature.ground_height);
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT && species == MONSTER_KEWNE_FIRST_VISIT) {
            species = MONSTER_KEWNE;
        }

        if (preview_actor == NULL) {
            NODE_HEADER(controller->menu)->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            controller->menu = NULL;
            menu->player_preview->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            menu->player_preview = NULL;
            menu->blink_cursor->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            menu->blink_cursor = NULL;
            if (menu->familiar_previews[COLLAR_SLOT_RED] != NULL) {
                menu->familiar_previews[COLLAR_SLOT_RED]->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                menu->familiar_previews[COLLAR_SLOT_RED] = NULL;
            }
            return;
        }

        init_monster_from_stats(preview_actor, (s16)species);
        preview_actor->creature.property_flags = 0;
        preview_actor->creature.state_flags = 0;
        copy_entity_record(preview_actor, &source->creature);
        preview_actor->creature.species = species;
        for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
            preview_actor->creature.status[i].type = STATUS_NONE;
            preview_actor->creature.status[i].timer = 0;
        }
        preview_actor->creature.mp = 0x64;
        preview_actor->creature.ground_height = 0;
        preview_actor->creature.state_flags &= ~(ACTOR_STATUS_MASK | ACTOR_MP_EMPTY);
        preview_actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        preview_actor->creature.state_flags |= ACTOR_HOVERING;
        unlink_entity_node(preview_actor);

        sprite = NODE_HEADER(preview_actor)->sprite;
        if (source->creature.property_flags & ACTOR_STAND_IN) {
            sprite->clut = get_entity_class(source) << 2;
        } else {
            sprite->clut = NODE_HEADER(source)->sprite->clut;
        }

        node = NODE_HEADER(preview_actor);
        preview = NODE_BODY(node);
        menu->familiar_previews[slot] = node;
        preview->saved_update = (void (*)())((unsigned long)node->update_callback | NODE_CALLBACK_RUNS);
        preview->owner = controller->menu;
        preview->slot = slot;
        unlink_node(node);
        retire_first_tracked_effect_by_owner(node);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        preview_actor->creature.speed_scale = 0xFF;
        node->update_callback = update_preview_monster_fade;
    }

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = update_selection_menu_shade;
        controller->shade = NODE_BODY(node);
    }
    controller->state++;
}
/* Sets up a shaded rectangle, fades its center to gray over eight updates, and fades it out when state
   3 is set. */
void update_selection_menu_shade(MenuFadeRect *effect, ObjectPosition *position) {
    s16 dark_frames;
    s16 light_frames;
    u8 dark_color;
    u8 light_color;

    switch (effect->state) {
    case SELECTION_SHADE_INIT:
        register_node(NODE_HEADER(effect), queue_four_shaded_quadrants);
        effect->x = 80;
        effect->extent_x = 160;
        effect->y = 88;
        effect->extent_y = 176;
        position->z.w.i = 64;
        effect->frames_left = 8;
        effect->state++;
                        /* fall through */
    case SELECTION_SHADE_IN:
        light_frames = effect->frames_left;
        if (light_frames != 0) {
            light_color = effect->color.c.b;
            effect->color.c.r = effect->color.c.g = effect->color.c.b =
                (light_color + ((0x60 - light_color) / light_frames));
        }
        effect->frames_left--;
        if (effect->frames_left > 0) {
            return;
        }
        effect->color.c.r = effect->color.c.g = effect->color.c.b = 0x60;
        effect->state++;
        return;
    case SELECTION_SHADE_OUT_INIT:
        effect->frames_left = 8;
        effect->state++;
                        /* fall through */
    case SELECTION_SHADE_OUT:
        dark_frames = effect->frames_left;
        if (dark_frames != 0) {
            dark_color = effect->color.c.b;
            effect->color.c.r = effect->color.c.g = effect->color.c.b = (dark_color + ((0 - dark_color) / dark_frames));
        }
        effect->frames_left--;
        if (effect->frames_left > 0) {
            return;
        }
        NODE_MARK_REMOVE(effect);
        break;
    default:
        return;
    }
}

/* Creates a selection menu controller, sets the initial value, and starts its message mode and script. */
ObjectNodeHeader *create_selection_menu_controller(s16 selected_slot) {
    ObjectNodeHeader *object;
    SelectionController *body;

    selection_menu_closing = 0;
    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = update_selection_menu_controller;
        body = NODE_BODY(object);
        body->selected = selected_slot;
        set_message_mode(MESSAGE_MODE_FAMILIAR_COMMAND);
        call_message_mode_handler();
        submit_script_with_registered_context(familiar_position_prompt_text);
    }
    return object;
}
/* Projects a three-by-three terrain preview and its actor sprites, then restores the view transform. */
s32 draw_three_by_three_terrain_grid(Objects *formation_menu, ObjectPosition *position, LitMeshSprite *mesh) {
    MapGrid *geometry = &scene_geometry;
    DungeonMenuTerrainScratch *scratch;
    GameWork *game_work;
    MapVertex *vertices;
    SVECTOR *normals;
    LitMeshFace *face;
    LitMeshQuadPacket *prim;
    ObjectNodeHeader *main_node;
    ObjectNodeHeader *blink_node;
    s16 saved_rotation[4];
    s16 saved_rotation_offset[4];
    s32 col;
    s32 row;
    s32 cell_index;
    s32 cell_x;
    s32 cell_y;
    MenuMeshCell *cells;
    s32 xy1;
    s32 xy2;
    s32 xy3;
    s32 i;

    vertices = geometry->vertices;
    normals = geometry->surface_planes;
    PushMatrix();
    cell_y = -96;
    scratch = (DungeonMenuTerrainScratch *)0x1F800000;
    scratch->scale.vx = mesh->scale[0];
    scratch->scale.vy = mesh->scale[1];
    scratch->scale.vz = (mesh->scale[0] + mesh->scale[1]) >> 1;
    game_work = &g_game_work;
    cells = menu_mesh_cells;
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;
    TransMatrix(&scratch->matrix, &scratch->translation);
    RotMatrix((SVECTOR *)&mesh->rotation[0], &scratch->matrix);
    ScaleMatrix(&scratch->matrix, &scratch->scale);
    SetRotMatrix(&scratch->matrix);
    SetTransMatrix(&scratch->matrix);
    scratch->ot = &game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    prim = game_work->draw_buffer->packetCursor;
    scratch->vertices[0].packed.xy = 0;
    scratch->vertices[0].packed.z = 0;
    scratch->depth_base = RotTransPers(&scratch->vertices[0].vector, &scratch->projected_origin, &scratch->depth_cue,
                                       &scratch->gte_flag) -
                          39;
    for (row = 0, cell_index = 0; row < FORMATION_GRID_SIDE; row++) {
        cell_x = -96;
        for (col = 0; col < FORMATION_GRID_SIDE; col++, cell_index++) {
            if (menu_mesh_cells[cell_index].face_list_index != 0) {
                for (face = geometry->cell_faces[menu_mesh_cells[cell_index].face_list_index];; face++) {
                    u32 *corner0_xy = &scratch->vertices[0].packed.xy;
                    u32 *corner1_xy = &scratch->vertices[1].packed.xy;
                    u32 *corner2_xy = &scratch->vertices[2].packed.xy;
                    u32 *corner3_xy = &scratch->vertices[3].packed.xy;

                    *corner0_xy =
                        (u16)(vertices[face->vertex_indices[0]].xy.parts.x + cell_x) |
                        ((cell_y + vertices[face->vertex_indices[0]].xy.parts.y) << 16);
                    xy1 = (u16)(vertices[face->vertex_indices[1]].xy.parts.x + cell_x) |
                          ((cell_y + vertices[face->vertex_indices[1]].xy.parts.y) << 16);
                    xy2 = (u16)(vertices[face->vertex_indices[2]].xy.parts.x + cell_x) |
                          ((cell_y + vertices[face->vertex_indices[2]].xy.parts.y) << 16);
                    xy3 = (u16)(vertices[face->vertex_indices[3]].xy.parts.x + cell_x) |
                          ((cell_y + vertices[face->vertex_indices[3]].xy.parts.y) << 16);
                    scratch->vertices[0].packed.z =
                        vertices[face->vertex_indices[0]].z - menu_mesh_cells[cell_index].bias;
                    *corner1_xy = xy1;
                    scratch->vertices[1].packed.z =
                        vertices[face->vertex_indices[1]].z - menu_mesh_cells[cell_index].bias;
                    *corner2_xy = xy2;
                    scratch->vertices[2].packed.z =
                        vertices[face->vertex_indices[2]].z - menu_mesh_cells[cell_index].bias;
                    *corner3_xy = xy3;
                    scratch->vertices[3].packed.z =
                        vertices[face->vertex_indices[3]].z - menu_mesh_cells[cell_index].bias;
                    scratch->facing = RotAverageNclip4(&scratch->vertices[0].vector, &scratch->vertices[1].vector,
                                                       &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                                                       &prim->xy0, &prim->xy1, &prim->xy2, &prim->xy3,
                                                       &scratch->depth_cue, &scratch->depth, &scratch->gte_flag);
                    if (scratch->facing > 0) {
                        scratch->depth -= scratch->depth_base;
                        if (scratch->depth > 0 && scratch->depth < GPU_ORDER_DEPTH_COUNT) {
                            NormalColorCol(&normals[face->normal_uv2.halves.normal_index], &game_work->view.tint.c,
                                           &prim->color.c);
                            prim->uv_clut.word = face->uv_clut;
                            prim->uv_page.word = face->uv_page;
                            prim->uv2 = face->normal_uv2.halves.uv2;
                            prim->uv3 = face->uv3_flags.halves.uv3;
                            if (mesh->color.c.r != COLOR_NEUTRAL_LEVEL) {
                                prim->color.c.r = (prim->color.c.r * mesh->color.c.r) >> 7;
                                prim->color.c.g = (prim->color.c.g * mesh->color.c.g) >> 7;
                                prim->color.c.b = (prim->color.c.b * mesh->color.c.b) >> 7;
                            }
                            setlen(prim, GPU_POLY_FT4_LENGTH);
                            AddPrim(scratch->ot + scratch->depth, prim);
                            prim++;
                        }
                    }
                    if ((face->uv3_flags.halves.counts_flags & TOWN_FACE_END_MASK) == TOWN_FACE_END) {
                        break;
                    }
                }
            }
            cells[cell_index].bias = 0;
            cell_x += TILE_SIZE;
        }
        cell_y += TILE_SIZE;
    }

    game_work->draw_buffer->packetCursor = prim;
    saved_rotation[0] = game_work->view.camera_rotation.parts.camera_rotation_x;
    saved_rotation[1] = game_work->view.camera_rotation.parts.camera_rotation_y;
    saved_rotation[2] = game_work->view.camera_rotation.parts.viewAngle;
    saved_rotation_offset[0] = game_work->view.view_rotation_offset.vx;
    saved_rotation_offset[1] = game_work->view.view_rotation_offset.vy;
    saved_rotation_offset[2] = game_work->view.view_rotation_offset.vz;
    game_work->view.view_rotation_offset.vx = 0;
    game_work->view.view_rotation_offset.vy = 0;
    game_work->view.view_rotation_offset.vz = 0;
    game_work->view.camera_rotation.parts.camera_rotation_x = mesh->rotation[0];
    game_work->view.camera_rotation.parts.camera_rotation_y = mesh->rotation[1];
    game_work->view.camera_rotation.parts.viewAngle = mesh->rotation[2];

    if (formation_menu->player_preview != NULL) {
        scratch->vertex_y_offset = 0;
        project_sprite_commands(NODE_BODY(formation_menu->player_preview), formation_menu->player_preview->position,
                                formation_menu->player_preview->sprite, scratch->depth_base);
        main_node = formation_menu->player_preview;
        menu_mesh_cells[FORMATION_CENTER_CELL].bias = -2;
        draw_camera_facing_sprite(main_node->position, main_node->sprite, -2, scratch->depth_base);
    }
    for (i = 0; i < FORMATION_SLOT_COUNT; i++) {
        if (formation_menu->familiar_previews[i] != NULL) {
            scratch->vertex_y_offset = 0;
            project_sprite_commands(NODE_BODY(formation_menu->familiar_previews[i]),
                                    formation_menu->familiar_previews[i]->position,
                                    formation_menu->familiar_previews[i]->sprite, scratch->depth_base);
            draw_camera_facing_sprite(formation_menu->familiar_previews[i]->position,
                                      formation_menu->familiar_previews[i]->sprite, 0, scratch->depth_base);
        }
    }
    blink_node = formation_menu->blink_cursor;
    if (blink_node != NULL && !(blink_node->sprite->flags & SPRITE_HIDDEN)) {
        draw_sprite_clipped(NODE_BODY(blink_node), blink_node->position, blink_node->sprite, scratch->depth_base);
    }

    game_work->view.view_rotation_offset.vx = saved_rotation_offset[0];
    game_work->view.view_rotation_offset.vy = saved_rotation_offset[1];
    game_work->view.view_rotation_offset.vz = saved_rotation_offset[2];
    game_work->view.camera_rotation.parts.camera_rotation_x = saved_rotation[0];
    game_work->view.camera_rotation.parts.camera_rotation_y = saved_rotation[1];
    game_work->view.camera_rotation.parts.viewAngle = saved_rotation[2];
    PopMatrix();
    return 0;
}
#undef S16
#undef U16
#undef S32

/* Negates camera X and Y rotation and clears Z rotation in scratch memory. Draws the camera-facing shadow with the
 * third argument as world Z and the fourth as depth bias. */
void draw_camera_facing_sprite(ObjectPosition *position, SpriteFrameState *sprite, s16 world_z, s32 depth_bias) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *g = &g_game_work;

    scratch->angles.vz = 0;
    scratch->angles.vx = -g->view.camera_rotation.parts.camera_rotation_x;
    scratch->angles.vy = -g->view.camera_rotation.parts.camera_rotation_y;
    draw_sprite_shadow(position, sprite, world_z, depth_bias);
}

/* Queues four shaded quads fading from each linked rectangle's center color to black at its edges. */
s32 queue_four_shaded_quadrants(MenuFadeRect *rect, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    GameWork *work = &g_game_work;
    ObjectNodeHeader *next_node;
    POLY_G4 *shade;
    DR_MODE *draw_mode;
    s32 i;
    s16 edge;
    u32 color;

    for (;;) {
        for (i = 3; i >= 0; i--) {
            shade = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = shade + 1;
            shade->x0 = shade->x2 = rect->x;
            if (i & 1) {
                edge = rect->x - rect->extent_x;
            } else {
                edge = rect->x + rect->extent_x;
            }
            shade->x1 = shade->x3 = edge;
            shade->y0 = shade->y1 = rect->y;
            if (i & 2) {
                edge = rect->y - rect->extent_y;
            } else {
                edge = rect->y + rect->extent_y;
            }
            shade->y2 = shade->y3 = edge;
            color = rect->color.word;
            /* BYTES: Each corner color is stored with the code byte as one word; member stores change the code. */
            *(u32 *)&shade->red2 = *(u32 *)&shade->red1 = *(u32 *)&shade->red3 = 0;
            /* BYTES: The first color is stored with the code byte as one word; member stores change the code. */
            *(u32 *)&shade->red0 = color;
            SetPolyG4(shade);
            shade->code |= GPU_CODE_SEMI_TRANS;
            AddPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + position->z.w.i, shade);
        }

        draw_mode = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_SUBTRACT, 0, 0), NULL);
        AddPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + position->z.w.i, draw_mode);

        next_node = NODE_HEADER(rect)->chain_next;
        if (next_node == NULL) {
            break;
        }
        rect = NODE_BODY(next_node);
        position = next_node->position;
    }
    return 0;
}
