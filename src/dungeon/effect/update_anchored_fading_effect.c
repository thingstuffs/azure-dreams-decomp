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

/* Update an anchored effect with fading, damped vertical motion, and optional flashing. */
void update_anchored_fading_effect(ActorValuePopupBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 rebound_speed;
    s32 velocity;
    s32 rebound_velocity;
    s32 half_speed;
    s32 update_value;
    u16 fade_in_ticks;
    u16 fade_out_ticks;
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
        motion->x.w.i = ((u16)motion->x.w.i - (effect->anchor_x - anchor->x.w.i));
        effect->anchor_x = effect->anchor_position->x.w.i;
        motion->y.w.i = ((u16)motion->y.w.i - (effect->anchor_y
            - effect->anchor_position->y.w.i));
        effect->anchor_y = effect->anchor_position->y.w.i;
        motion->z.w.i = ((u16)motion->z.w.i - (effect->anchor_z
            - effect->anchor_position->z.w.i));
        effect->anchor_z = effect->anchor_position->z.w.i;
    }
    switch (effect->phase) {
    case 0:
        motion->velocity_z.v = 0x200000;
        motion->z.w.i -= 0x40;
        effect->bounce_velocity.at00.v = 0x200000;
        sprite->scale_x = sprite->scale_y = 0x1000;
        register_node(NODE_HEADER(effect), attached_fade_draw_address);
        effect->phase_ticks = 0x10;
        effect->phase++;
    /* fallthrough */
    case 1:
        fade_in_ticks = --effect->phase_ticks;
        if ((s16) fade_in_ticks > 0) {
            fade_in_brightness = sprite->color.c.b;
            next_brightness = fade_in_brightness + ((s32) (0x80 - fade_in_brightness) / (s16) fade_in_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_brightness;
        } else {
            effect->phase++;
        }
        break;
    case 3:
        effect->phase_ticks--;
        if ((s16)effect->phase_ticks <= 0) {
            update_value = 8;
            effect->phase_ticks = update_value;
            effect->phase++;
        }
        break;
    case 4:
        fade_out_ticks = --effect->phase_ticks;
        if ((s16) fade_out_ticks > 0) {
            fade_out_brightness = sprite->color.c.b;
            next_brightness = fade_out_brightness + ((s32) (0 - fade_out_brightness) / (s16) fade_out_ticks);
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = next_brightness;
        } else {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    case 2:
    default:
        break;
    }
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    effect->frame_count++;
    if ((s16)effect->frame_count & 1) {
        velocity = motion->velocity_z.v;
        update_value = velocity >> 1;
        half_speed = velocity >> 0x11;
        if (half_speed < 0) {
            half_speed = 0 - half_speed;
        }
        motion->velocity_z.v = update_value;
        if (half_speed < 2) {
            rebound_velocity = 0 - ((s32) effect->bounce_velocity.at00.v >> 1);
            effect->bounce_velocity.at00.v = rebound_velocity;
            motion->velocity_z.v = rebound_velocity;
            rebound_speed = effect->bounce_velocity.at02.v;
            if (rebound_speed < 0) {
                rebound_speed = 0 - rebound_speed;
            }
            if (rebound_speed < 2) {
                if (effect->phase < 3) {
                    effect->phase = 3;
                    effect->phase_ticks = 8;
                }
            }
        }
    }
    if (effect->flashing != 0) {
        update_value = 0x2CF0F0F0;
        if (effect->frame_count & 3) {
            update_value = 0x2C404040;
        }
        sprite->color.word = update_value;
    }
}
