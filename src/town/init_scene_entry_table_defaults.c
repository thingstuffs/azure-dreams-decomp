#include "common.h"
#include "town.h"

typedef struct {
    s32 value;
} __attribute__((packed)) PackedWord;

extern PackedWord weapon_shop_registered_scene_entries_default_header[3];

/* Initialize a record with the default header and field values. */
void *init_scene_entry_table_defaults(void *record) {
    *(PackedWord *)record = weapon_shop_registered_scene_entries_default_header[0];
    ((u8 *)record)[5] = 15;
    ((u8 *)record)[4] = 2;
    ((u8 *)record)[7] = 0;
    ((u8 *)record)[6] = 0;
    ((u8 *)record)[8] = 1;
    ((u8 *)record)[9] = 1;
    ((u8 *)record)[11] = 0;
    ((u8 *)record)[10] = 0;
    ((u8 *)record)[13] = 0;
    ((u8 *)record)[12] = 0;
    return record;
}
