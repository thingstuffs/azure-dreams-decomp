#include "frontend/libcard_callbacks_api.h"
#include "common.h"
#include "engine/graphics.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Draw callback of the card menu nodes: forward the node body and sprite to draw_tinted_node_sprites_scratch. */
s32 card_boot_render_panel_hierarchy(void *body, struct ObjectPosition *position, MenuDisplayNode *node) {
    s16 result = draw_tinted_node_sprites_scratch(body, position, node);

    return result;
}
