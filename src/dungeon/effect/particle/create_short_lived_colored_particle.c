#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"
#include "engine/node.h"
#include "sdk/libc.h"

   /* ((S_8016583C_0 *)arg0)->unk_08 in create_short_lived_colored_particle */

/* Spawn an effect at an offset from the source with randomized horizontal velocity. */
void create_short_lived_colored_particle(ObjectNodeHeader *source, s16 duration, s32 scale, s16 offset_x, s16 offset_y, s16 offset_z,
    s32 velocity_z) {
    SpriteFrameState *sprite;
    ColoredLinearParticleBody *effect_state;
    ObjectNodeHeader *effect;
    s32 held_scale ;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        held_scale = scale;
        effect->update_callback = (void *)&tick_colored_linear_effect;
        effect->position->x.w.i =
            (s16) (source->position->x.unsigned_parts.integer + offset_x);
        effect->position->y.w.i =
            (s16) (source->position->y.unsigned_parts.integer + offset_y);
        effect->position->z.w.i =
            (s16) (source->position->z.unsigned_parts.integer + offset_z);
        effect_state = NODE_BODY(effect);
        effect_state->origin_x = (u16) source->position->x.unsigned_parts.integer;
        effect_state->origin_y = (u16) source->position->y.unsigned_parts.integer;
        effect_state->origin_z = (u16) source->position->z.unsigned_parts.integer;
        effect->position->velocity_x.v = (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_y.v = (((rand() & 0x7FFF) - 0x4000) * 0x10);
        effect->position->velocity_z.v = velocity_z;
        effect_state->unk_14 = duration;
        effect_state->ticks_remaining = 8;
        effect_state->total_ticks = 8;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->scale_y = 0x200;
        sprite->scale_x = 0x200;
        sprite->color.word = held_scale;
        sprite->flags = (u16) (sprite->flags & 0xFFF3);
        effect_state->launch_color.word = held_scale;
        effect_state->current_color.word = held_scale;
        effect_state->display_color = held_scale;
        effect_state->sprite_template = particle_sprite_template;
        sprite->source = &effect_state->sprite_template;
    }
}
