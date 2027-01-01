#include "dungeon/actor/actor_page.h"
#include "dungeon/level/floor_flags.h"
#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/menu_callbacks_api.h"
#include "shared/pad_state.h"
#include "town/player/overlay_height_data.h"

enum ViewportState {
    VIEWPORT_RESET = 0,
    VIEWPORT_HOLD = 1,
    VIEWPORT_FOLLOW = 0x10,
    VIEWPORT_SHRINK = 0x20,
    VIEWPORT_RESUME = 0x30,
};

/* Update the viewport transition, blending its bounds, center, scale, and brightness. */
void update_viewport_transition(MapViewportTransition *transition, ObjectPosition *center, SpriteFrameState *sprite,
                                s32 *unused_context) {
    GameWork *input;
    s32 initial_floor_flags;
    u8 brightness;

    input = &g_game_work;
    if (dungeon_floor_flags & FLOOR_MAP_VIEW_HIDDEN) {
        if (transition->state < VIEWPORT_SHRINK) {
            transition->state = VIEWPORT_SHRINK;
        }
    }
    initial_floor_flags = dungeon_floor_flags;
    if (initial_floor_flags & FLOOR_MAP_VIEW_HOLD) {
        dungeon_floor_flags = initial_floor_flags & ~FLOOR_MAP_VIEW_HIDDEN;
        if (transition->state >= 2) {
            transition->state = VIEWPORT_RESET;
            transition->frames_left = 8;
        }
        transition->idle_frames = 0;
        dungeon_floor_flags &= ~FLOOR_MAP_BACKDROP;
    } else if ((u32)((u16)transition->state - VIEWPORT_SHRINK) < 0x10) {
        if (!(dungeon_floor_flags & FLOOR_MAP_VIEW_HIDDEN)) {
            transition->state = VIEWPORT_RESUME;
        }
    }
    if (transition->state != VIEWPORT_RESET || (dungeon_player_actor->actor.creature.state_flags & ACTOR_BLIND)) {
        transition->idle_frames = 0;
        dungeon_floor_flags &= ~FLOOR_MAP_BACKDROP;
    }
    switch (transition->state) {
    case VIEWPORT_RESET:
        if (!(dungeon_floor_flags & FLOOR_MAP_VIEW_HOLD)) {
            transition->idle_frames++;
            if (transition->idle_frames == 31) {
                dungeon_floor_flags |= FLOOR_MAP_BACKDROP;
                create_fullscreen_grayscale_ramp(0);
            } else if (transition->idle_frames >= 32) {
                transition->idle_frames = 32;
            }
        }
        if (transition->frames_left > 0) {
            brightness = sprite->color.c.b;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                brightness + ((COLOR_NEUTRAL_LEVEL - brightness) / transition->frames_left);
            sprite->scale_y += (ONE * 3 - sprite->scale_y) / transition->frames_left;
            sprite->scale_x = sprite->scale_y;
            sprite->offset_x += (32 - sprite->offset_x) / transition->frames_left;
            sprite->offset_y += (32 - sprite->offset_y) / transition->frames_left;
            center->x.w.i += (160 - center->x.w.i) / transition->frames_left;
            center->y.w.i += (120 - center->y.w.i) / transition->frames_left;
            transition->view_corner.parts.x += (0 - transition->view_corner.parts.x) / transition->frames_left;
            transition->view_corner.parts.y += (0 - transition->view_corner.parts.y) / transition->frames_left;
            transition->view_width += (320 - transition->view_width) / transition->frames_left;
            transition->view_height += (MAP_VIEW_FULL_HEIGHT - transition->view_height) / transition->frames_left;
        }
        transition->frames_left--;
        if (transition->frames_left <= 0) {
            center->x.w.i = 160;
            center->y.w.i = 120;
            sprite->scale_x = sprite->scale_y = ONE * 3;
            sprite->offset_y = sprite->offset_x = 32;
            sprite->color.word = COLOR_NEUTRAL;
            transition->view_width = 320;
            transition->view_height = MAP_VIEW_FULL_HEIGHT;
            transition->view_corner.parts.x = 0;
            transition->view_corner.parts.y = 0;
            transition->frames_left = 0;
            if (dungeon_floor_flags & FLOOR_MAP_VIEW_HOLD) {
                transition->frames_left = 30;
                transition->state++;
            } else if (!(input->controller.held & PAD_SELECT)) {
                transition->frames_left = 4;
                transition->state = VIEWPORT_FOLLOW;
            }
        }
        break;
    case VIEWPORT_HOLD:
        transition->frames_left--;
        if (transition->frames_left > 0) {
            break;
        }
        transition->frames_left = 8;
        transition->state = VIEWPORT_FOLLOW;
        dungeon_floor_flags &= ~FLOOR_MAP_VIEW_HOLD;
        break;
    case VIEWPORT_FOLLOW:
        if (transition->frames_left != 0) {
            sprite->scale_y += (transition->target_scale - sprite->scale_y) / transition->frames_left;
            sprite->scale_x = sprite->scale_y;
            center->x.w.i += (transition->target_center_x - center->x.w.i) / transition->frames_left;
            center->y.w.i += (transition->target_center_y - center->y.w.i) / transition->frames_left;
            sprite->offset_x += (reference_tile_object.tile_x - sprite->offset_x) / transition->frames_left;
            sprite->offset_y += (reference_tile_object.tile_y - sprite->offset_y) / transition->frames_left;
            transition->view_corner.parts.x +=
                (transition->target_corner.parts.x - transition->view_corner.parts.x) / transition->frames_left;
            transition->view_corner.parts.y +=
                (transition->target_corner.parts.y - transition->view_corner.parts.y) / transition->frames_left;
            transition->view_width += (transition->target_width - transition->view_width) / transition->frames_left;
            transition->view_height += (transition->target_height - transition->view_height) / transition->frames_left;
            transition->frames_left--;
            if (transition->frames_left <= 0) {
                center->x.w.i = transition->target_center_x;
                center->y.w.i = transition->target_center_y;
                sprite->scale_x = sprite->scale_y = transition->target_scale;
                sprite->offset_x = reference_tile_object.tile_x;
                sprite->offset_y = reference_tile_object.tile_y;
                GAME_STATE->map_view.corner.parts.x = transition->view_corner.parts.x =
                    transition->target_corner.parts.x;
                GAME_STATE->map_view.corner.parts.y = transition->view_corner.parts.y =
                    transition->target_corner.parts.y;
                GAME_STATE->map_view.size.parts.x = transition->view_width = transition->target_width;
                GAME_STATE->map_view.size.parts.y = transition->view_height = transition->target_height;
            }
        } else {
            sprite->offset_x = reference_tile_object.tile_x;
            sprite->offset_y = reference_tile_object.tile_y;
        }
        if (input->controller.held & PAD_TRIANGLE) {
            if (input->controller.pressed & PAD_R1) {
                if (transition->target_scale < ONE * 5) {
                    transition->target_scale += ONE;
                    GAME_STATE->map_view.scale = transition->target_scale;
                } else {
                    transition->target_scale = 0;
                    GAME_STATE->map_view.scale = 0;
                }
                transition->frames_left = 4;
            }
        }
        if (!(input->controller.held & PAD_SELECT)) {
            break;
        }
        if (has_pending_actor_or_turn_action(NULL) != 0) {
            break;
        }
        restore_actor_script_when_unblocked();
        transition->idle_frames = 0;
        transition->state = VIEWPORT_RESET;
        transition->frames_left = 1;
        dungeon_floor_flags &= ~FLOOR_MAP_BACKDROP;
        break;
    case VIEWPORT_SHRINK:
        sprite->scale_y -= sprite->scale_y >> 2;
        if (sprite->scale_y < 0x100) {
            sprite->scale_y = 0;
        }
        break;
    case VIEWPORT_RESUME:
        transition->state = VIEWPORT_FOLLOW;
        transition->frames_left = 4;
        break;
    }
    queue_map_markers_with_black_background(transition);
}
