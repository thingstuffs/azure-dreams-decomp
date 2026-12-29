#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Returns the address of home_return_entry_bytes. */
u8 *get_home_return_entry_bytes(void) {
    return &home_return_entry_bytes;
}
