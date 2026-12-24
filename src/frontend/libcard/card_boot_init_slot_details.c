#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* func_80024BB4 is a second placed copy of init_card_choice_templates (same
 * bytes, entry, block, vector); that name binds to the copy at its home, so the
 * call keeps the address.  func_80024ACC is an unregistered code region. */

/* Store the owner, link the panel's heading templates, and lay out its display. */
void card_boot_init_slot_details(CardBootSlotDetails *panel, ObjectNodeHeader *parent)
{
    card_boot_set_slot_details_owner(&panel->parent, parent);
    func_80024BB4(&panel->heading, &panel->heading_block, &panel->heading_vector);
    card_boot_configure_slot_details_pieces(panel);
}
