#ifndef DUNGEON_EFFECT_RECTANGLE_EFFECT_UPDATED_DATA_H
#define DUNGEON_EFFECT_RECTANGLE_EFFECT_UPDATED_DATA_H

#include "common.h"

/* Halfword updated flag at 0x80026428. */
extern s16 pulsing_orb_part_updated;

/* pulsing_orb_part_updated records activity since the last check by Lasleep. */
enum OrbPartActivity {
    ORB_PART_IDLE = 0, /* The spell can end if no child sets the signal again */
    ORB_PART_UPDATED = 1, /* The orb just started or a child ran this frame */
};

#endif
