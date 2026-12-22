#include "common.h"
#include "engine/menu.h"
#include "slus.h"
#include "engine/text.h"

/* Stores the object's initial value and initializes its substructures. */
void initialize_menu_backdrop_layout(SevenEntryMenuBackdropBody *backdrop, struct ObjectNodeHeader *owner)
{
    set_menu_backdrop_owner(&backdrop->owner, owner);
    initialize_text_entity_templates((char *)backdrop + 0x210, &backdrop->template_block, &backdrop->template_vector);
    build_menu_backdrop_display_buffers(backdrop);
}
