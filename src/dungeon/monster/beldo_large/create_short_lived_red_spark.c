#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "slus.h"
#include "dungeon/effect.h"

/* Spawn a vertically flipped red spark for eight ticks at the given offset, with random horizontal velocity and the
 * supplied vertical velocity. */
void create_short_lived_red_spark(ObjectNodeHeader *source, s16 direction, s32 unused, s16 offset_x, s16 offset_y,
                                  s16 offset_z, s32 velocity_z) {
    s32 color_component;
    s32 sprite_flags;
    SpriteFrameState *sprite;
    ShortLivedRedSparkBody *effect_state;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = tick_linear_effect_with_double_refresh;
        effect->position->x.w.i =
            (source->position->x.w.i + offset_x);
        effect->position->y.w.i =
            (source->position->y.w.i + offset_y);
        effect->position->z.w.i =
            (source->position->z.w.i + offset_z);
        effect_state = NODE_BODY(effect);
        effect_state->origin_x = source->position->x.w.i;
        effect_state->origin_y = source->position->y.w.i;
        effect_state->origin_z = source->position->z.w.i;
        effect->position->velocity_x.v = (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_y.v = (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_z.v = velocity_z;
        effect_state->direction = direction;
        effect_state->ticks_remaining = 8;
        effect_state->total_ticks = 8;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->scale_y = 0x2AA;
        color_component = 0x20;
        sprite->color.c.b = color_component;
        sprite->scale_x = 0x2AA;
        sprite->color.c.r = COLOR_CHANNEL_MAX;
        sprite->color.c.g = color_component;
        sprite_flags = sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        sprite_flags |= SPRITE_FLIP_Y;
        sprite->flags = sprite_flags;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite_flags |= SPRITE_OWN_CLUT;
        sprite->flags = sprite_flags;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}
