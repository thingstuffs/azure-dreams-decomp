#include "common.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/emission_data.h"

/* Sets up an emitter's particle: links it to the emitter and gives it the position, the emitter's color and a half
 * size additive sprite. */
void initialize_emitter_colored_particle(EmitterParticleNode *node, TimedParticleEmitter *emitter,
                                       ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    SpriteFrameState *display_flags;
    SpriteFrameState *display_state;
    ObjectPosition *object_position;
    s32 source_value;

    node->body.source_emitter = emitter;
    func_70040A18(&node->header, project_sprite_chain_8004136C);
    display_flags = node->header.sprite;
    display_flags->tpage_abr = BLEND_ADD;
    display_flags->flags = display_flags->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    object_position = node->header.position;
    object_position->x.w.i = position->x.w.i;
    object_position->y.w.i = position->y.w.i;
    object_position->z.w.i = position->z.w.i;
    display_state = node->header.sprite;
    display_state->scale_x = display_state->scale_y = ONE / 2;
    node->body.color.word = emitter->color;
    source_value = emitter->color;
    display_state->clut = CLUT_ID(240, 503);
    display_state->color.word = source_value;
    display_state->flags |= SPRITE_OWN_CLUT;
    func_7003A7C4(display_state, positioned_effect_source, 0);
}
