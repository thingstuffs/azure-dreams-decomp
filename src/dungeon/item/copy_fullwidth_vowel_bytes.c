#include "common.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Copies two bytes from indefinite_article_n_suffix_text to the output for a full-width Latin vowel. */
void *copy_fullwidth_vowel_bytes(void *dst, void *character) {
    u8 second_byte;
    u8 *out = dst;
    u8 *src = indefinite_article_n_suffix_text;

    if ((*(u8 *)character == 0x82) &&
        ((second_byte = *((u8 *)character + 1), (second_byte == 0x81)) ||
         (second_byte == 0x89) || (second_byte == 0x95) ||
         (second_byte == 0x85) || (second_byte == 0x8F) ||
         (second_byte == 0x60) || (second_byte == 0x68) ||
         (second_byte == 0x74) || (second_byte == 0x64) ||
         (second_byte == 0x6E))) {
        *out++ = src[0];
        *out++ = src[1];
    }
    return out;
}
