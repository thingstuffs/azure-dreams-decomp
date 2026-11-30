#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"

#include "dungeon/level/room_count_data.h"

/* Return the first active record containing the coordinates, or -1 if none matches. */
s32 find_padded_rectangle(s32 pos_x, s32 pos_y) {
    DungeonRoom *record;
    s32 index;
    s32 initial_count;
    s32 result;
    s32 x;
    s32 y;
    s32 count;

    initial_count = dungeon_room_count;
    index = 0;
    if (initial_count > 0) {
        x = pos_x & 0xFFFF;
        y = pos_y & 0xFFFF;
        count = initial_count;
        do {
            record = &dungeon_rooms[index];
            if (record->active != 0) {
                u16 left = record->x;
                if (x >= left - 1 && left + record->w >= x) {
                    u16 top = record->y;
                    if (y >= top - 1 && top + record->h >= y) {
                        result = (s16)index;
                        return result;
                    }
                }
            }
            index++;
        } while (index < count);
    }
    result = -1;
    return result;
}
