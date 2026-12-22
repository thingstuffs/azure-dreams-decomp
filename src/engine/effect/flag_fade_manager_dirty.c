#include "common.h"

#include "engine/effect.h"
#include "engine/node.h"
#include "slus/data.h"

/* Unlinks the fade manager node and requests its removal. */
void flag_fade_manager_dirty(void)
{
    FadeManagerBody *manager = &fade_manager_state;

    unlink_node_if_registered(manager);
    NODE_HEADER(manager)->flags |= NODE_REMOVE;
    object_flag_block_scalar_alias |= 0x8000;
}
