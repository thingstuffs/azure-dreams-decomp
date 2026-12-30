#include "engine/graphics/sprite_list.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/effect.h"
#include "dungeon/effect/popup_body.h"

#include "dungeon/data.h"

/* Moves a value popup along with its actor: it brightens, bounces lower and lower, rests and fades out; it can
 * flash. */
void update_value_popup_fading_out(ActorValuePopupBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 rebound_speed;
    s32 velocity;
    s32 rebound_velocity;
    s32 half_speed;
    s32 ticks_velocity_or_color;
    s16 fade_in_ticks;
    s16 fade_out_ticks;
    u8 fade_out_brightness;
    u8 fade_in_brightness;
    u8 next_brightness;
    ObjectNodeHeader *owner;
    ObjectPosition *anchor;

    owner = effect->owner;
    if (owner != NULL) {
        if (owner->flags & NODE_REMOVE) {
            effect->owner = NULL;
            effect->anchor_position = NULL;
        }
    }
    anchor = effect->anchor_position;
    if (anchor != NULL) {
        position->x.w.i -= effect->anchor_x - anchor->x.w.i;
        effect->anchor_x = effect->anchor_position->x.w.i;
        position->y.w.i -= effect->anchor_y - effect->anchor_position->y.w.i;
        effect->anchor_y = effect->anchor_position->y.w.i;
        position->z.w.i -= effect->anchor_z - effect->anchor_position->z.w.i;
        effect->anchor_z = effect->anchor_position->z.w.i;
    }
    switch (effect->phase) {
    case VALUE_POPUP_BEGIN:
        position->velocity_z.v = WORLD_UNITS(32);
        position->z.w.i -= 64;
        effect->bounce_velocity.v = 0x200000;
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(NODE_HEADER(effect), project_and_draw_sprite_node_chain);
        effect->phase_ticks = 16;
        effect->phase++;
    /* fallthrough */
    case VALUE_POPUP_FADE_IN:
        fade_in_ticks = --effect->phase_ticks;
        if (fade_in_ticks > 0) {
            fade_in_brightness = sprite->color.c.b;
            next_brightness = fade_in_brightness + ((COLOR_NEUTRAL_LEVEL - fade_in_brightness) / fade_in_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_brightness;
        } else {
            effect->phase++;
        }
        break;
    case VALUE_POPUP_REST:
        effect->phase_ticks--;
        if (effect->phase_ticks <= 0) {
            ticks_velocity_or_color = 8;
            effect->phase_ticks = ticks_velocity_or_color;
            effect->phase++;
        }
        break;
    case VALUE_POPUP_LEAVE:
        fade_out_ticks = --effect->phase_ticks;
        if (fade_out_ticks > 0) {
            fade_out_brightness = sprite->color.c.b;
            next_brightness = fade_out_brightness + ((0 - fade_out_brightness) / fade_out_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_brightness;
        } else {
            NODE_MARK_REMOVE(effect);
        }
        break;
    case VALUE_POPUP_BOUNCE:
    default:
        break;
    }
    position->z.v += position->velocity_z.v;
    effect->frame_count++;
    if (effect->frame_count & 1) {
        velocity = position->velocity_z.v;
        ticks_velocity_or_color = velocity >> 1;
        half_speed = velocity >> 17;
        if (half_speed < 0) {
            half_speed = 0 - half_speed;
        }
        position->velocity_z.v = ticks_velocity_or_color;
        if (half_speed < 2) {
            rebound_velocity = 0 - (effect->bounce_velocity.v >> 1);
            effect->bounce_velocity.v = rebound_velocity;
            position->velocity_z.v = rebound_velocity;
            rebound_speed = effect->bounce_velocity.w.i;
            if (rebound_speed < 0) {
                rebound_speed = 0 - rebound_speed;
            }
            if (rebound_speed < 2) {
                if (effect->phase < VALUE_POPUP_REST) {
                    effect->phase = VALUE_POPUP_REST;
                    effect->phase_ticks = 8;
                }
            }
        }
    }
    if (effect->flashing != 0) {
        ticks_velocity_or_color = GPU_COLOR_WORD(GPU_POLY_FT4, POPUP_FLASH_BRIGHT_RGB);
        if (effect->frame_count & 3) {
            ticks_velocity_or_color = GPU_COLOR_WORD(GPU_POLY_FT4, POPUP_FLASH_DIM_RGB);
        }
        sprite->color.word = ticks_velocity_or_color;
    }
}
