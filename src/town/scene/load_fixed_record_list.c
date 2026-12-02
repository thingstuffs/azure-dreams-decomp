/* Relinked copy of town/func_808BB5EC (func_808BB5EC.c); retail differs only at relocation sites; the twin's jump loop is spelled as the indexed do-while of its sibling func_808816D8. */
#include "town/scene/list_setup.h"
#include "common.h"
#include "town/scene.h"

typedef void (*TownFunc3)(const u8 *, const u8 *, s32);
typedef void (*TownFunc1)(s32);
typedef struct {
    u8 unk0[0x64];
    TownFunc3 func_64;
    u8 unk68[8];
    TownFunc1 func_70;
} TownState;
typedef struct {
    u8 unk0[0x10];
    u8 *ptr_10;
} TownData;
extern void func_80000C8C(void);
extern TownState *D_00000E68[];
extern TownData *D_00000E5C[];

/* Sets up town data and resolves record indices through the lookup table. */
void load_fixed_record_list(s32 unused_list_length, s32 unused_record_value) {
    u8 *data;

    if (fixed_record_list_load_guard != 0) {
        D_00000E68[0]->func_64(fixed_record_list_assert_format, fixed_record_list_assert_filename, 0x4B);
        D_00000E68[0]->func_70(1);
    }
    fixed_record_list_load_guard = 1;
    func_80000C8C();
    D_00000E5C[0]->ptr_10 = fixed_record_list_rows;
    data = D_00000E5C[0]->ptr_10;
    {
        s32 limit;
        s32 check;
        s32 sentinel;
        s32 i;
        TownSceneListRow *rec;
        check = data[1];
        limit = 0x80;
        if (check != limit) {
            sentinel = 0x80;
            rec = (TownSceneListRow *)(data + 1);
            i = 0;
            do {
                *(s32 *)((u8 *)&rec[i] + 0xB) = fixed_record_list_index_lookup_pointer[0][*(s32 *)((u8 *)&rec[i] + 0xB)];
                i++;
            } while (rec[i].tag != sentinel);
        }
    }
}
