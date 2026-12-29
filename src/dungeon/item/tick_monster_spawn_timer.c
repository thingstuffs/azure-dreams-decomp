#include "dungeon/item.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_status.h"

#include "dungeon/level/room_count_data.h"


/* On floors with rooms, counts down to the next monster; when the timer runs out, resets it to 32 to 63 and tries to
 * spawn a floor monster. */
void tick_monster_spawn_timer(void) {
    if (dungeon_room_count != 0) {
        g_dungeon_status.monster_spawn_timer--;
        if (g_dungeon_status.monster_spawn_timer < 0) {
            g_dungeon_status.monster_spawn_timer = (generate_random_value() & 0x1F) | 0x20;
            spawn_floor_monster_from_table(FLOOR_SPAWN_TIMED);
        }
    }
}
