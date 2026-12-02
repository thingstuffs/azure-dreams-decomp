#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/devkit.h"


typedef struct {
    u8 pad[0x5C];
    s32 (*callback)(s32);
} CallbackOwner;

extern CallbackOwner *devkit_callback_owner[4];

/* Return the index of the callback value in the byte table, or its terminator. */
s32 find_devkit_callback_value_index(void)
{
    ByteTable byte_table;
    s32 callback_value;
    s32 index;

    byte_table = devkit_callback_lookup_bytes;
    callback_value = devkit_callback_owner[0]->callback(11);
    index = 0;
    while (byte_table.bytes[index] != 0) {
        if (byte_table.bytes[index] == callback_value) {
            break;
        }
        index++;
    }
    return index;
}
