#include "dungeon/effect/shade.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"


/* Creates an effect of the given color at the source, with a lifetime of 60. */
void create_colored_source_effect(ObjectNodeHeader *source, u32 color)
{
    TimedEmitterNode *effect;
    SpriteFrameState *render;
    ObjectPosition *position;
    u32 packed_color;

    effect = func_7003CF18(NODE_WITH_SPRITE);
    if (effect != 0) {
        render = effect->header.sprite;
        effect->header.update_callback = update_emitter_and_spawn_particles;
        effect->body.anchor = source;
        effect->body.lifetime = 0x3C;
        render->tpage_abr = BLEND_ADD;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = effect->header.position;
        position->x.w.i = source->position->x.w.i;
        position->y.w.i = source->position->y.w.i;
        position->z.w.i = source->position->z.w.i;

        render = effect->header.sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        packed_color = *&color;
        render->scale_x = render->scale_y = ONE;
        render->color.word = packed_color;
        effect->body.color = packed_color;
        render->clut = CLUT_ID(DUNGEON_PARTICLE_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render->flags |= SPRITE_OWN_CLUT;
        func_7003A7C4(render, positioned_effect_source, 0);
        active_particle_emitter_count[0]++;
    }
}
