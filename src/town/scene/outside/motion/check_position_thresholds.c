#include "common.h"
#include "town/player/coordinates.h"
#include "town/player.h"

/* Return zero when position[0] is below 0xF45 and position[1] is at least 0x1127. */
s32 check_position_thresholds(void) {
    s16 position[4];

    copy_scene_payload_position(position);
    if (position[0] >= 3909 || position[1] < 4391) {
        return 1;
    }
    return 0;
}
