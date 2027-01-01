#include "common.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Append two table bytes followed by two bytes of value 7. */
u8 *append_article_a_and_two_sevens(u8 *dst) {
    *dst++ = indefinite_article_a_text[0];
    *dst++ = indefinite_article_a_text[1];
    *dst++ = SCRIPT_OP_NOP_07;
    *dst++ = SCRIPT_OP_NOP_07;
    return dst;
}
