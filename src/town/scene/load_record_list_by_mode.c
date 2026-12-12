#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/scene/list_setup.h"

#include "town/data.h"

typedef struct TownGlobals {
    u8 pad_0000[0x3514];
    char data3514[0x28];
    char data353C[4048];
    TownSceneListRow data450C[9];
    TownSceneListRow *table[12];
    s32 flag45F0;
    u8 pad45F4[0x10];
    TownSceneListOwner *state4604;
    u8 pad4608[4];
    s32 *lookup460C;
    TownOverlayTraceMethods *callbacks4610;
} TownGlobals;

extern TownGlobals D_town_data_view __asm__("D_00000000");
extern TownGlobals D_town_ptr_view __asm__("D_00000000");
extern TownGlobals D_town_flag_load_view __asm__("D_00000000");

/* Runs setup callbacks, chooses the mode-specific record list, and remaps fields until the terminator. */
void load_record_list_by_mode(s32 table_index, s32 mode) {
    TownSceneListRow *rows;
    s32 sentinel;
    u8 *tags;
    s32 i;
    if (D_town_flag_load_view.flag45F0 != 0) {
        D_town_ptr_view.callbacks4610->print(
            D_town_data_view.data3514, D_town_ptr_view.data353C, 0xE1);
        D_town_ptr_view.callbacks4610->set_mode(1);
    }
    D_town_data_view.flag45F0 = 1;
    shift_index_and_add_offset_b();
    if (mode == 2) {
        D_town_ptr_view.state4604->rows = D_town_ptr_view.data450C;
    } else {
        D_town_ptr_view.state4604->rows = D_town_ptr_view.table[table_index];
    }
    rows = D_town_ptr_view.state4604->rows;
    if (rows->tag != 0x80) {
        sentinel = 0x80;
        tags = &rows->tag;
        i = 0;
        do {
            TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
            row->key =
                D_town_ptr_view.lookup460C[row->key];
            i++;
        } while (tags[i * sizeof(*rows)] != sentinel);
    }
}
