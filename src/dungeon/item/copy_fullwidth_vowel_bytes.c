#include "common.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "engine/text.h"

/* Copies two bytes from indefinite_article_n_suffix_text to the output for a full-width Latin vowel. */
u8 *append_article_n_before_fullwidth_vowel(u8 *dst, const u8 *character) {
    u8 second_byte;
    u8 *src = indefinite_article_n_suffix_text;

    if ((character[0] == FULLWIDTH_ALNUM_LEAD) &&
        ((second_byte = character[1], (second_byte == 0x81)) ||
         (second_byte == 0x89) || (second_byte == 0x95) ||
         (second_byte == 0x85) || (second_byte == 0x8F) ||
         (second_byte == 0x60) || (second_byte == 0x68) ||
         (second_byte == 0x74) || (second_byte == 0x64) ||
         (second_byte == 0x6E))) {
        *dst++ = src[0];
        *dst++ = src[1];
    }
    return dst;
}
