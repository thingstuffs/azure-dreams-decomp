#include "dungeon/effect/shade.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect.h"

/* Start a 55-tick emitter at the source. Try to spawn a particle when the incremented age is odd and below 23. */
/* Start a 55-tick emitter at the source. Try to spawn a particle when the incremented age is odd and below 23. */
void create_periodic_source_color_effect(ObjectNodeHeader *source, u32 color) {
    TimedEmitterNode *effect;
    SpriteFrameState *render;
    ObjectPosition *position;
    u32 packed_color;

    effect = effects_alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != NULL) {
        render = effect->header.sprite;
        effect->header.update_callback = spawn_periodic_source_effect;
        effect->body.anchor = source;
        effect->body.lifetime = 55;
        render->tpage_abr = BLEND_ADD;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = effect->header.position;
        position->x.w.i = source->position->x.w.i;
        position->y.w.i = source->position->y.w.i;
        position->z.w.i = source->position->z.w.i;

        render = effect->header.sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        /* BYTES: Reading the color directly changes how it is retained across allocation. */
        packed_color = *&color;
        render->scale_y = ONE;
        render->scale_x = ONE;
        render->color.word = packed_color;
        effect->body.color = packed_color;
        render->clut = CLUT_ID(DUNGEON_PARTICLE_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render->flags |= SPRITE_OWN_CLUT;
        effects_select_record_entry_and_value(render, positioned_effect_source, 0);
        active_particle_emitter_count[0]++;
    }
}
