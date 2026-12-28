#include "common.h"
#include "slus/spadstk.h"
#include "engine/graphics.h"
#include "shared/menu_display.h"

/* Calls draw_tinted_node_sprites on a temporary scratchpad stack (SDK SetSpadStack/ResetSpadStack), restores the original stack, and returns zero. */
s32 draw_tinted_node_sprites_scratch(void *body, struct ObjectPosition *unused_position, struct MenuDisplayNode *node)
{
    SetSpadStack(SPAD_STACK_ADDR);
    draw_tinted_node_sprites(body, node);
    ResetSpadStack();
    return 0;
}
