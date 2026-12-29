#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"



/* Creates the additive, quarter-size burst emitter 56 units above the Selfi of Ghosh's scene, with a countdown of
 * 30. */
void create_burst_above_selfi(void) {
    ObjectPosition *source_pos;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    ObjectPosition *effect_pos;
    GhoshOverheadBurstBody *effect_state;

    source_pos = ghosh_boss_node->position;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != (void *)0) {
        effect_state = NODE_BODY(effect);
        effect_state->countdown.remaining_ticks = 0x1E;
        effect_state->countdown.duration = 0x1E;
        effect->update_callback = &update_dual_variant_burst_emitter;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = effect->position;
        effect_pos->x.v = source_pos->x.v;
        effect_pos->y.v = source_pos->y.v;
        effect_pos->z.v = source_pos->z.v + (-0x380000);
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->color.c.r = sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.b = 0;
        effect_state->sprite_source = ghosh_boss_overhead_sprite_source_template;
        sprite->source = &effect_state->sprite_source;
    }
}
