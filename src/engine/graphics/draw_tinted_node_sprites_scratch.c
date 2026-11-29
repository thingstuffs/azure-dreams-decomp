#include "common.h"
#include "slus/spadstk.h"
#include "engine/graphics.h"
#include "shared/menu_display.h"

/* Calls draw_tinted_node_sprites on a temporary scratchpad stack (SDK SetSpadStack/ResetSpadStack), restores the original stack, and returns zero. */
int draw_tinted_node_sprites_scratch(void *forwarded_ptr, int unused_arg, struct CardDisplayNode *node)
{
    SetSpadStack(SPAD_STACK_ADDR);
    draw_tinted_node_sprites(forwarded_ptr, node);
    ResetSpadStack();
    return 0;
}
