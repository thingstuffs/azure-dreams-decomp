#include "dungeon/effect/shade.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_effect_source.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/motion.h"

void D_8010B158(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Create a colored effect at its source position. */
void create_brief_positioned_color_effect(ColorEffectSource *source, s32 color)
{
    SourceColorEffect *effect;
    SpriteFrameState *render;
    ObjectPosition *position;
    u32 packed_color;

    effect = func_8003CF18(18);
    if (effect != 0) {
        render = effect->render;
        effect->update_callback = D_8010B158;
        effect->source = source;
        effect->lifetime = 0x1E;
        render->tpage_abr = 32;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = effect->position;
        position->x.w.i = source->position->x.w.i;
        position->y.w.i = source->position->y.w.i;
        position->z.w.i = source->position->z.w.i;

        render = effect->render;
        render->color.c.b = 128;
        render->color.c.g = 128;
        render->color.c.r = 128;
        packed_color = *&color;
        render->scale_y = 4096;
        render->scale_x = 4096;
        render->color.word = packed_color;
        effect->color = packed_color;
        render->clut = 0x7DCE;
        render->flags |= SPRITE_OWN_CLUT;
        func_8003A7C4(render, positioned_effect_source, 0);
        emitted_effect_counter[0]++;
    }
}
