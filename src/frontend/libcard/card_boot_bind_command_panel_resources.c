#include "common.h"
#include "shared/resident_resources.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "slus.h"


/* Initialize the object's shared references and three data block references. */
void card_boot_bind_command_panel_resources(CardCommandPanelBody *object)
{

    void *shared_data;
    void *primary_table;
    void *secondary_table;
    void *kind_value;
    s32 slot_index;

    kind_value = get_menu_count_template(3);
    slot_index = 0;
    primary_table = cached_selection_row_left_template;
    secondary_table = cached_selection_row_middle_template;
    shared_data = &object->highlight_packets;
    object->entries[CARD_COMMAND_HEADING]->payload.data = kind_value;
    object->entries[CARD_COMMAND_MARKER]->payload.data = menu_leaf_template_6;
    do {
        object->entries[CARD_COMMAND_LEFT + slot_index]->payload.data = primary_table;
        object->entries[CARD_COMMAND_RIGHT + slot_index]->payload.data = secondary_table;
        object->entries[CARD_COMMAND_HIGHLIGHT + slot_index]->payload.data = shared_data;
        object->entries[CARD_COMMAND_LABELS + slot_index]->payload.data = object->label_text[slot_index];
        slot_index++;
    } while (slot_index < 3);
}
