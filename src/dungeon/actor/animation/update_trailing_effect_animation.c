#include "dungeon/actor/animation.h"
#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"


/* The trail animation loops relative to trailing_effect_frame_limit. */
enum TrailFrameLoop {
    TRAIL_FRAME_REWIND = 6, /* Rewind six entries from the last frame to restart the inclusive loop */
};

/* ActorTrailWork.state controls the head when the trail has no preceding link. */
enum TrailHeadState {
    TRAIL_APPROACH_TARGET = 0, /* Brighten the trail head and move it to its target along a curved path */
    /* Pulse the owner if present and remove the head when its brightness falls below 17 */
    TRAIL_FADE_AND_FLASH_OWNER = 1,
};

/* The trail update reads and shifts selected samples of ActorTrailWork.history. */
enum TrailHistoryIndex {
    TRAIL_CURRENT_SAMPLE = 0, /* Store the current position before moving the link */
    TRAIL_FOLLOW_SAMPLE = 2, /* Position a follower at this older sample of the preceding link */
    TRAIL_JITTER_SAMPLE = 4, /* Offset this older position randomly for the other end of the drawn segment */
    TRAIL_LAST_SHIFTED_SAMPLE = 6, /* Shift the preceding sample into the last history entry updated each tick */
};

/* Update a trailing effect's position, brightness, and animation frame. */
void update_trailing_effect_animation(ActorTrailWork *effect, ObjectPosition *transform, SpriteFrameState *sprite)
{
    s32 history_index;
    s16 brightness;
    s32 brightness_delta;
    u8 source_brightness;
    u16 brightness_offset;
    s16 phase;
    s16 frames_left;
    s16 fade_brightness;
    SpritePartTexture *next_frame;
    u8 fade_in_brightness;
    u8 fade_out_brightness;
    void *related;
    ObjectNodeHeader *parent;
    SpriteFrameState *related_sprite;
    ActorTrailWork *linked_data;

    for (history_index = TRAIL_LAST_SHIFTED_SAMPLE; history_index > 0; history_index--) {
        effect->history[history_index].x = effect->history[history_index - 1].x;
        effect->history[history_index].y = effect->history[history_index - 1].y;
        effect->history[history_index].z = effect->history[history_index - 1].z;
    }

    effect->history[TRAIL_CURRENT_SAMPLE].x = transform->x.w.i;
    effect->history[TRAIL_CURRENT_SAMPLE].y = transform->y.w.i;
    effect->history[TRAIL_CURRENT_SAMPLE].z = transform->z.w.i;

    related = effect->follow;
    if (related == 0) {
        phase = effect->state;
        switch (phase) {
        case TRAIL_APPROACH_TARGET:
            transform->x.w.i += ((effect->target->x.w.i - transform->x.w.i) * 4) /
                               effect->timer;
            transform->y.w.i += ((effect->target->y.w.i - transform->y.w.i) * 4) /
                               effect->timer;
            transform->z.v +=
                (effect->target->z.v -
                 (rsin(effect->timer * 42) << 12) -
                 transform->z.v) /
                effect->timer;

            if (effect->brightness < 0xC0) {
                effect->brightness += 0x10;
            }
            fade_in_brightness = effect->brightness;
            sprite->color.c.g = fade_in_brightness;
            sprite->color.c.b = fade_in_brightness;
            sprite->color.c.r = fade_in_brightness;

            frames_left = effect->timer - 1;
            effect->timer = frames_left;
            if (frames_left <= 0) {
                transform->x.w.i = effect->target->x.w.i;
                transform->y.w.i = effect->target->y.w.i;
                transform->z.w.i = effect->target->z.w.i;
                effect->state++;
            }
            break;
        case TRAIL_FADE_AND_FLASH_OWNER:
            related = effect->owner;
            if (related != 0) {
                related = NODE_HEADER(related)->sprite;
                related_sprite = related;
                related_sprite->color.c.r = ((effect->ticks & 3) * 0x10) + 0x40;
                related_sprite->color.c.g = ((effect->ticks & 3) * 0x10) + 0x40;
                related_sprite->color.c.b = ((effect->ticks & 3) * 0x10) + 0x40;
            }

            fade_brightness = effect->brightness;
            fade_brightness -= fade_brightness >> 3;
            effect->brightness = fade_brightness;
            fade_out_brightness = effect->brightness;
            sprite->color.c.g = fade_out_brightness;
            sprite->color.c.b = fade_out_brightness;
            sprite->color.c.r = fade_out_brightness;

            if (effect->brightness < 0x11) {
                NODE_MARK_REMOVE(effect);
            }
        }
    } else {
        related = NODE_BODY(related);
        linked_data = related;
        transform->x.w.i = linked_data->history[TRAIL_FOLLOW_SAMPLE].x;
        transform->y.w.i = linked_data->history[TRAIL_FOLLOW_SAMPLE].y;
        transform->z.w.i = linked_data->history[TRAIL_FOLLOW_SAMPLE].z;

        parent = effect->follow;
        related = parent->sprite;
        related_sprite = related;
        source_brightness = related_sprite->color.c.r;
        brightness_offset = effect->shade_offset;
        brightness_delta = source_brightness - brightness_offset;
        brightness = brightness_delta;
        if ((s16)brightness_delta < 0x20) {
            brightness = 0;
        }

        frames_left = effect->timer - 1;
        effect->timer = frames_left;
        if ((frames_left <= 0) && (brightness == 0)) {
            NODE_MARK_REMOVE(effect);
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }

    transform->velocity_x.w.i = effect->history[TRAIL_JITTER_SAMPLE].x + (rand() & 0xF) - 8;
    transform->velocity_y.w.i = effect->history[TRAIL_JITTER_SAMPLE].y + (rand() & 0xF) - 8;
    transform->velocity_z.w.i = effect->history[TRAIL_JITTER_SAMPLE].z + (rand() & 0xF) - 8;

    next_frame = sprite->source;
    next_frame++;
    sprite->source = next_frame;
    if (trailing_effect_frame_limit < next_frame) {
        sprite->source = trailing_effect_frame_limit - TRAIL_FRAME_REWIND;
    }
    effect->ticks++;
}
