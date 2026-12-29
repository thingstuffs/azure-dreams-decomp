#include "script_symbols.h"
#include "common.h"

#include "engine/object.h"
#include "engine/runtime.h"

/* On success set the return flag and clear the death flag. On defeat do the reverse. */
void set_dungeon_exit_flags(s32 successful) {
    if (successful != 0) {
        set_resident_bitmap_bit(sn_return_successful);
        clear_resident_bitmap_bit(sn_dungeon_exit_dead);
        return;
    }
    clear_resident_bitmap_bit(sn_return_successful);
    set_resident_bitmap_bit(sn_dungeon_exit_dead);
}
