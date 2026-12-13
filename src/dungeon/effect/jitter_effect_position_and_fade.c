#include "common.h"
#include "sdk/libc.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect.h"

#include "dungeon/data.h"
extern u16 child_effects_alive_count;

/* Jitters the sprite around its base coordinates, cycles its commands, and fades it. */
void jitter_effect_position_and_fade(JitterEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 axes_left;
    u16 *base_coord;
    s32 jitter;
    s32 fade;
    u16 base_value;
    u16 next_scale;
    SpritePartCommand *next_command;
    SpritePartCommand *table_end;
    u8 brightness;
    ObjectPosition *anchor;
    Fixed1616 *motion_axis;

    anchor = effect->anchor;
    child_effects_alive_count++;
    if (anchor != 0) {
        position->velocity_x.w.i = anchor->x.w.i;
        position->velocity_y.w.i = effect->anchor->y.w.i;
        position->velocity_z.w.i = effect->anchor->z.w.i;
    }
    motion_axis = &position->x;
    base_coord = effect->base_position;
    axes_left = 3;
    do {
        axes_left--;
        jitter = (rand() & 0xF) - 8;
        base_value = *base_coord;
        base_coord++;
        motion_axis->w.i = base_value + jitter * jitter_phase_amplitudes[effect->phase];
        motion_axis++;
    } while (axes_left > 0);
    next_command = sprite->source;
    next_command++;
    sprite->source = next_command;
    /* The seven arc trail commands end where the amplitude bytes begin. */
    table_end = (SpritePartCommand *)jitter_phase_amplitudes;
    if (next_command >= table_end) {
        sprite->source = table_end - 7;
    }
    next_scale = sprite->scale_y - sprite->scale_y / 24;
    sprite->scale_y = next_scale;
    sprite->scale_x = next_scale;
    fade = (u16)effect->fade;
    fade -= 8;
    effect->fade = fade + effect->phase / 2;
    brightness = effect->fade;
    sprite->color.c.b = brightness;
    sprite->color.c.g = brightness;
    sprite->color.c.r = brightness;
    if (effect->fade <= 0) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
