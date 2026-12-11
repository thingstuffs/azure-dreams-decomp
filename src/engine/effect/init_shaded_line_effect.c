#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"


struct ObjectPosition;
struct SpriteFrameState;

/* Initialize the object callbacks, display entry, rendering defaults, and position. */
void init_shaded_line_effect(ObjectNodeHeader *node, s16 entry_index) {
    SpriteFrameState *render_state;
    ObjectPosition *position;
    ShadedLineEffectBody *line;

    node->update_callback = update_shaded_line_effect;
    line = NODE_BODY(node);
    line->state = 0;
    line->timer = 0;
    line->rows_moved = 0;
    line->y = 0;
    line->line_width = 0;
    line->slot = entry_index;
    render_state = node->sprite;
    render_state->color.word = 0x808080;
    render_state->scale_y = 0x1000;
    render_state->scale_x = 0x1000;
    render_state->source = shaded_line_render_templates + entry_index;
    render_state->flags |= 0x80;
    register_node(node, draw_linked_sprites);
    position = node->position;
    position->x.v = 0;
    position->y.v = 0;
    position->z.v = 0x600000;
}
