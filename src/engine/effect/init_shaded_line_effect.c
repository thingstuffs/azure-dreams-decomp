#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"


struct ObjectPosition;
struct SpriteFrameState;

/* Prepare the indexed line sprite hidden at (0, 0, 96) and register its update and draw callbacks. */
void init_shaded_line_effect(ObjectNodeHeader *node, s16 entry_index) {
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ShadedLineEffectBody *line;

    node->update_callback = update_shaded_line_effect;
    line = NODE_BODY(node);
    line->state = CUE_LINE_WAIT;
    line->timer = 0;
    line->rows_moved = 0;
    line->y = 0;
    line->line_width = 0;
    line->slot = entry_index;
    render_state = node->sprite;
    render_state->color.word = COLOR_NEUTRAL;
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->source = shaded_line_render_templates + entry_index;
    render_state->flags |= SPRITE_HIDDEN;
    register_node(node, draw_linked_sprites);
    position = node->position;
    position->x.v = 0;
    position->y.v = 0;
    position->z.v = WORLD_UNITS(96);
}
