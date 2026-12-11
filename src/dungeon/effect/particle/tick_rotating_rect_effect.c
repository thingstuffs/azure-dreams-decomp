#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"

typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} __attribute__((packed)) Rect;

typedef struct {
    s16 x;
    s16 y;
} Point;

extern Rect rotating_rect_effect_clip_rect;
extern void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);

/* Updates a timed effect around the rectangle's center and flags its expiration. */
void tick_rotating_rect_effect(RotatingClippedSpriteBody *effect, ObjectPosition *unused, SpriteFrameState *phase_state)
{
    Rect rect;
    Point center;
    u16 timer;

    rect = rotating_rect_effect_clip_rect;
    center.x = rect.x + ((s16)rect.w >> 1);
    center.y = rect.y + ((s16)rect.h >> 1);
    phase_state->angle_z += 0x28;
    draw_transformed_sprite_with_clip_rect(effect, &rect, &center, 1, 1);

    timer = effect->ticks_remaining - 1;
    effect->ticks_remaining = timer;
    if ((s16)timer <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
