#include "common.h"
#include "frontend/libcard/save_heading.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
u8 *func_80027080(u8 *packets, s32 width, s32 height);       /* extern */

/* Initializes the object and positions its four components. */
void card_boot_initialize_save_heading_layout(CardHeadingDrawState *object) {
    format_save_heading_text(object);
    func_80027080(object->value_text, 0x36, 0x10);
    card_boot_bind_save_heading(object);
    object->links[SAVE_HEADING_TITLE]->block->fields.x = 0x8E;
    object->links[SAVE_HEADING_TITLE]->block->fields.y = 0x82;
    object->links[SAVE_HEADING_LEFT]->block->fields.x = 9;
    object->links[SAVE_HEADING_LEFT]->block->fields.y = 0xA;
    object->links[SAVE_HEADING_RIGHT]->block->fields.x = 0x42;
    object->links[SAVE_HEADING_RIGHT]->block->fields.y = 0xA;
    object->links[SAVE_HEADING_VALUE]->block->fields.x = 0x24;
    object->links[SAVE_HEADING_VALUE]->block->fields.y = 0xA;
}
