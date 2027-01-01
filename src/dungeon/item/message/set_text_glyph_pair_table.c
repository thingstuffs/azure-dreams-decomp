#include "common.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Stores the address the floor setup passes in text_glyph_pair_table_pointer. */
void set_text_glyph_pair_table(TextGlyphPair *glyph_pairs) {
    text_glyph_pair_table_pointer = glyph_pairs;
}
