#include "common.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Sets the value stored in text_glyph_pair_table_pointer. */
void set_continuation_value(s32 value) {
    text_glyph_pair_table_pointer = value;
}
