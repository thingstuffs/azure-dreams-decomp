/* Menu backdrop helpers from the resident collector. */
#include "engine/graphics/sprite_packet.h"
#include "slus.h"
#include "engine/menu.h"
#include "engine/texture.h"
#include "slus/data.h"

/* Initialize four embedded records and then the containing object. */
void build_menu_backdrop_display_buffers(SevenEntryMenuBackdropBody *backdrop)
{
    build_ellipse_glow_commands(&backdrop->ellipse_glow.commands);
    build_menu_backdrop_corner_glow(&backdrop->upper_glow.commands);
    build_menu_backdrop_corner_glow_mirrored(&backdrop->lower_glow.commands);
    init_tpage_prims(backdrop->tile_page_commands);
    layout_menu_backdrop_display_entries(backdrop);
}

/* Link entries using the fixed index table and limit seven; returns the chain. */
void *link_menu_backdrop_display_nodes(struct AnimatedPanelLink **entries)
{
    return build_reverse_indexed_chain(entries, menu_backdrop_link_indices, 7);
}

/* Store a word through the supplied pointer. */
void set_menu_backdrop_owner(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner)
{
    *dest = owner;
}
