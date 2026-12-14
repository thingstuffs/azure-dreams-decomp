#include "engine/camera/position_work.h"
#include "dungeon/effect/shade/update_oscillating_fading_effect.h"
#include "dungeon/level.h"
#include "sdk/libgte.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "dungeon/effect/shade.h"


/* Bobs a linked object above terrain, grows and fades its sprite, and restores the camera target on
   completion. */
void update_oscillating_fading_effect(BoltBurst *effect, ObjectPosition *position, SpriteFrameState *visual) {
    s16 initialized;
    s16 fade_ticks;
    s16 height_limit;
    s16 ticks_left;
    s16 angle;
    s16 step;
    s32 fade_numerator;
    s32 fade_level;
    s32 wave_height;
    s32 height_offset;
    u16 angle_step;
    u16 amplitude;
    u16 scale;
    u16 initial_value;
    GameView *global_state;
    ObjectPosition *transform;
    void *slot_work;
    CameraPositionWork *view_state;

    pulsing_bolt_effect_updated = 1;
    global_state = (&g_game_work.view);
    slot_work = &global_state->slot[0].unk_04;
    view_state = slot_work;
    initialized = effect->initialized;
    initial_value = effect->initialized;
    if (initialized == 0) {
        effect->initialized = initial_value + 1;
        transform = NODE_HEADER(effect->target)->position;
        effect->position_snapshot = *transform;
        if ((view_state->position_source == &view_reference_entity) && (effect->target == primary_actor_record)) {
            view_state->position_source = &effect->position_snapshot;
            effect->restore_camera = 9;
        }
    }
    effect->angle_step = 0x40U;
    effect->ticks_left = (u16) (effect->ticks_left - 1);
    effect->angle = (u16) (effect->angle + 0x96);
    ticks_left = effect->ticks_left;
    if (ticks_left >= 0x51) {
        effect->amplitude = (u16) (effect->amplitude + 4);
    } else if (ticks_left < 0x32) {
        amplitude = effect->amplitude - 5;
        effect->amplitude = amplitude;
        if ((s16) amplitude < 0) {
            effect->amplitude = 0U;
        }
    }
    fade_ticks = effect->ticks_left;
    if (fade_ticks < 0x14) {
        fade_numerator = fade_ticks << 7;
        fade_level = fade_numerator / 20;
        visual->color.c.b = fade_level;
        visual->color.c.g = fade_level;
        visual->color.c.r = fade_level;
    }
    scale = visual->scale_x;
    visual->angle_z = (u16) (visual->angle_z + 0x10);
    if (scale < 0x1000U) {
        visual->scale_x = (u16) (scale + 0x100);
        visual->scale_y = (u16) (visual->scale_y + 0x100);
    }
    angle = effect->angle;
    angle_step = effect->angle_step;
    for (step = 0; step < 0x20; step++) {
        angle += angle_step;
        if (angle >= 0x1001) {
            angle -= 0x1000;
        }
    }
    transform = NODE_HEADER(effect->target)->position;
    wave_height = rsin(angle) * effect->amplitude;
    height_offset = wave_height * 2;
    transform->z.v = height_offset;
    transform->z.v = (s32) (height_offset + effect->base_height);
    height_limit = sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i, position->z.w.i);
    if (height_limit < transform->z.w.i) {
        transform->z.w.i = height_limit;
    }
    if (effect->ticks_left <= 0) {
        effect->spell->burst_done = 1;
        if (effect->restore_camera == 9) {
            view_state->position_source = &view_reference_entity;
        }
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
/* Warning: struct S_80083178 is not defined (only forward-declared) */
