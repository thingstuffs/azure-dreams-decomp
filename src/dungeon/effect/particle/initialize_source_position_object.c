#include "common.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect.h"

/* Sets up an emitter's particle: links it to the emitter and gives it the position, the emitter's color and a half
 * size additive sprite. */
void initialize_emitter_colored_particle(EmitterParticleNode *node, TimedParticleEmitter *emitter,
                                       ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    SpriteFrameState *sprite;
    SpriteFrameState *display_state;
    ObjectPosition *object_position;
    s32 color;

    node->body.source_emitter = emitter;
    func_70040A18(&node->header, project_sprite_chain_8004136C);
    sprite = node->header.sprite;
    sprite->tpage_abr = BLEND_ADD;
    sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    object_position = node->header.position;
    object_position->x.w.i = position->x.w.i;
    object_position->y.w.i = position->y.w.i;
    object_position->z.w.i = position->z.w.i;
    display_state = node->header.sprite;
    display_state->scale_x = display_state->scale_y = ONE / 2;
    node->body.color.word = emitter->color;
    color = emitter->color;
    display_state->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    display_state->color.word = color;
    display_state->flags |= SPRITE_OWN_CLUT;
    func_7003A7C4(display_state, positioned_effect_source, 0);
}
