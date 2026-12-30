#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "dungeon/effect/shade.h"
#include "dungeon/spell/dark_wave/projectile_trail_and_bursts.h"
#include "dungeon/effect/shade_callbacks_api.h"

#define UNALIGNED32(expr) (expr)

/* Creates the damage guard effect on the projectile's target, starting 50 units above it. */
void create_attached_effect(ResolvedItemProjectile *projectile, ObjectPosition *unused_position,
                            SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *render_data;
    ObjectNodeHeader *effect;
    AttachedEffectBody *effect_state;
    ObjectPosition *source_position;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    effect_state = NODE_BODY(effect);
    if (effect != NULL) {
        effect_state->color_mask = 0x78;
        effect_state->unk_5C = 0x78;
        effect_state->target = projectile->target;
        effect->update_callback = update_attached_effect;
        register_node(effect, project_sprite_chain);
        render_data = effect->sprite;
        render_data->tpage_abr = BLEND_ADD_QUARTER;
        render_data->depth_bias = 0;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        source_position = NODE_HEADER(projectile->target)->position;
        position = effect->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i - 50;
        render_data = effect->sprite;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_data->scale_x = render_data->scale_y = 0;
        effect_state->part = attached_effect_sprite_source;
        render_data->source = &effect_state->part;
    }
}
