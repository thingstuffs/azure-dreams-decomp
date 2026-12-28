#include "common.h"
#include "frontend/libcard.h"
#include "frontend/card/server_imports.h"

/* Draw callback of the development kit's card nodes: hand the node body, position and display node on to the drawer. */
s16 card_dev_render_panel_hierarchy(void *body, struct ObjectPosition *position, struct MenuDisplayNode *node) {
    return draw_tinted_node_sprites_scratch_8004DBDC(body, position, node);
}
