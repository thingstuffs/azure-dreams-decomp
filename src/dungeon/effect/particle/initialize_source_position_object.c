#include "common.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/emission_data.h"

/* Initialize the object from its source and position, then configure its display state. */
void initialize_source_position_object(EmitterParticleNode *object, TimedParticleEmitter *source,
                                       ObjectPosition *position, s32 unused)
{
    SpriteFrameState *display_flags;
    SpriteFrameState *display_state;
    ObjectPosition *object_position;
    s32 source_value;

    object->body.source_emitter = source;
    func_70040A18(object, &D_8004136C);
    display_flags = object->header.sprite;
    display_flags->tpage_abr = 0x20;
    display_flags->flags = display_flags->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    object_position = object->header.position;
    object_position->x.w.i = position->x.w.i;
    object_position->y.w.i = position->y.w.i;
    object_position->z.w.i = position->z.w.i;
    display_state = object->header.sprite;
    display_state->scale_y = 0x800;
    display_state->scale_x = 0x800;
    object->body.color.word = source->color;
    source_value = source->color;
    display_state->clut = 0x7DCF;
    display_state->color.word = source_value;
    display_state->flags |= SPRITE_OWN_CLUT;
    func_7003A7C4(display_state, positioned_effect_source, 0);
}
