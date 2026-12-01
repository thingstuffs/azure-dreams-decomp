#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "engine/graphics.h"

typedef struct S_80045C34 S_80045C34;

extern s32 func_80167088(s32 limit);

/* Spawns an effect near the source with randomized position and sprite scale. */
void create_jittered_landing_spark(ObjectNodeHeader *source)
{
    s32 base_x;
    s32 base_y;
    s32 y_jitter;
    s32 x_jitter;
    s32 scale;
    ObjectPosition *source_pos;
    SpriteFrameState *sprite;
    ScatterLandingSparksOnGridBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_transform;

    effect = allocate_flagged_object_node(0x12);
    if (effect != 0) {
        (effect->update_callback) = &update_landing_particle_fade;
        x_jitter = rand() & 0x3F;
        base_x =
            source->position->x.unsigned_parts.integer - 0x20;
        effect->position->x.w.i =
            base_x + x_jitter;
        y_jitter = rand() & 0x3F;
        source_pos = source->position;
        base_y = source_pos->y.unsigned_parts.integer - 0x1A0;
        effect->position->y.w.i =
            base_y + y_jitter;
        effect->position->z.w.i =
            (s16)(source->position->z.unsigned_parts.integer -
                  0x100);
        effect_transform = effect->position;
        effect_transform->velocity_y.v = 0;
        effect_transform->velocity_x.v = 0;
        effect->position->velocity_z.v = 0x200000;
        register_node(effect, &draw_linked_sprites_clipped);
        sprite = effect->sprite;
        sprite->flags =
            (u16)(sprite->flags & 0xFFF3);
        scale = 0x1000 / (s32)(func_80167088(5) + 6);
        sprite->color.c.r = 0xFF;
        sprite->color.c.b = 0x20;
        sprite->color.c.g = 0x20;
        sprite->scale_y = (s16)scale;
        sprite->scale_x = (s16)scale;
        effect_state = NODE_BODY(effect);
        effect_state->sprite_template = particle_sprite_template;
        sprite->source = &effect_state->sprite_template;
    }
}
