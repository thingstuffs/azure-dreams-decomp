#include "engine/graphics/sprite_list.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/effect.h"
#include "dungeon/effect/popup_body.h"

#include "dungeon/data.h"

/* After any delay, follow the anchor while available, fade in the value popup and damp its bounce. Shrink and lower
 * it on exit, flashing only when requested. */
void update_value_popup_shrinking_out(ActorValuePopupBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 rebound_speed;
    s32 velocity;
    s32 rebound_velocity;
    s32 damped_speed;
    s32 ticks_velocity_or_color;
    s16 fade_frames;
    s16 shrink_frames;
    u16 scale;
    u8 brightness;
    ObjectNodeHeader *parent;
    ObjectPosition *parent_pos;

    parent = effect->owner;
    if (parent != NULL) {
        if (parent->flags & NODE_REMOVE) {
            effect->owner = NULL;
            effect->anchor_position = NULL;
        }
    }
    if (effect->start_delay != 0) {
        effect->start_delay--;
        return;
    }
    parent_pos = effect->anchor_position;
    if (parent_pos != NULL) {
        position->x.w.i -= effect->anchor_x - parent_pos->x.w.i;
        effect->anchor_x = effect->anchor_position->x.w.i;
        position->y.w.i -= effect->anchor_y - effect->anchor_position->y.w.i;
        effect->anchor_y = effect->anchor_position->y.w.i;
        position->z.w.i -= effect->anchor_z - effect->anchor_position->z.w.i;
        effect->anchor_z = effect->anchor_position->z.w.i;
    }
    switch (effect->phase) {
    case VALUE_POPUP_BEGIN:
        position->velocity_z.v = WORLD_UNITS(32);
        position->z.w.i -= 128;
        effect->bounce_velocity.v = 0x200000;
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(NODE_HEADER(effect), project_and_draw_sprite_node_chain);
        effect->phase_ticks = 16;
        effect->phase++;
    /* fallthrough */
    case VALUE_POPUP_FADE_IN:
        fade_frames = --effect->phase_ticks;
        if (fade_frames > 0) {
            brightness = sprite->color.c.b;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                brightness + ((COLOR_NEUTRAL_LEVEL - brightness) / fade_frames);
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
        shrink_frames = --effect->phase_ticks;
        if (shrink_frames > 0) {
            scale = sprite->scale_y;
            sprite->scale_x = sprite->scale_y = scale + ((0 - scale) / shrink_frames);
            position->z.w.i += 6;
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
        damped_speed = velocity >> 17;
        if (damped_speed < 0) {
            damped_speed = 0 - damped_speed;
        }
        position->velocity_z.v = ticks_velocity_or_color;
        if (damped_speed < 2) {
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
