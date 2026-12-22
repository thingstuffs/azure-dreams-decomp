#include "frontend/libcard/message.h"
#include "frontend/libcard.h"
#include "shared/object_flags.h"

void prepare_save_heading_layout(CardHeadingDrawState *heading, ObjectNodeHeader *owner) {
    set_save_heading_owner(&heading->owner, owner);
    func_800271C0(&heading->display, &heading->display_block, &heading->display_vector);
    card_boot_initialize_save_heading_layout(heading);
}
