#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "frontend/card.h"
#include "main/data.h"

typedef struct MainValue {
    u8 pad0[0xC];
    s16 type;
    u8 padE[8];
    s16 flags;
} MainValue;

/* Sets output fields from the value's type and propagates its high flag bit. */
void set_value_output_position(MainValue **value_slot, ObjectPosition *output, MainValue *value)
{
    value = *value_slot;
    if (value->type == 0 && (value->flags & 2) != 0) {
        output->x.w.i = card_value_flagged_output_x[0];
    } else {
        output->x.w.i = card_value_default_output_x[0];
    }
    output->y.w.i = card_value_output_y_by_type[value->type];
    if ((value->flags & 0x8000) != 0) {
        NODE_HEADER(value_slot)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
