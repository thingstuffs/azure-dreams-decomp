#include "town/scene/script_hooks.h"
#include "common.h"
#include "town/scene.h"

/* f_LandBuildingNo: returns the indexed table byte. */
s32 f_LandBuildingNo(s32 entry_index, s32 unused_1, s32 unused_2, s32 unused_3) {
    u8 *table_page = (u8 *)0x80010000;
    return *(table_page + entry_index * 2 + 0x33A4);
}
