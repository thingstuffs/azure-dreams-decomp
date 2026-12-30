#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "slus.h"
#include "dungeon/effect.h"

/* Set up a half-size additive fading particle at the supplied position, retaining the emitter and copying its color. */
void init_fading_particle_from_emitter(ObjectNodeHeader *object, TimedParticleEmitter *emitter,
                                       ObjectPosition *position, SpriteFrameState *unused_sprite) {
    SpriteFrameState *render_config;
    SpriteFrameState *render_data;
    ObjectPosition *object_position;
    FadingMotionParticleBody *body;
    s32 color;
    u16 flags;

    body = NODE_BODY(object);
    body->source_emitter = emitter;
    register_node(object, project_sprite_chain);
    render_config = object->sprite;
    render_config->tpage_abr = BLEND_ADD;
    render_config->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    object_position = object->position;
    object_position->x.w.i = position->x.w.i;
    object_position->y.w.i = position->y.w.i;
    object_position->z.w.i = position->z.w.i;
    render_data = object->sprite;
    render_data->scale_x = render_data->scale_y = ONE / 2;
    body->color.word = emitter->color;
    color = emitter->color;
    flags = render_data->flags;
    render_data->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    flags |= SPRITE_OWN_CLUT;
    render_data->color.word = color;
    render_data->flags = flags;
    select_record_entry_and_value(render_data, &fading_sprite_entries, 0);
}
