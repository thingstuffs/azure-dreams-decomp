#include "town/shop.h"

typedef struct StorageChoiceColors {
    u8 bytes[16];
} StorageChoiceColors;

extern StorageChoiceColors storage_choice_template_values;

/* Writes the table value at entry_index - 2 to the selected entry's destination. */
void write_choice_template_value(StorageMenuObject *menu, s32 entry_index) {
    StorageChoiceColors values;

    values = storage_choice_template_values;
    menu->parts[entry_index]->position->color.word = ((s32 *)values.bytes)[entry_index - 2];
}
