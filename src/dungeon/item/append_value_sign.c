#include "common.h"
#include "engine/text.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Append two bytes selected by the sign of the value, or nothing for zero. */
u8 *append_value_sign(s32 value, u8 *buffer) {
    u8 *dst;

    dst = buffer;
    if (value != 0) {
        u8 *src;

        src = value_sign_text_pointer[0];
        if (value <= 0) {
            src += TEXT_CELL_BYTES;
        }

        *dst++ = *src++;
        *dst++ = *src++;
    }
    return dst;
}
