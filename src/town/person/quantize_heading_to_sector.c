#include "common.h"
#include "shared/game_work.h"
#include "town/person.h"

/*
 * Returns the sector, out of sectorCount, that is nearest to the camera heading plus a quarter turn minus
 * referenceAngle.
 */
s32 quantize_heading_to_sector(s32 referenceAngle, s16 sectorCount)
{
    GameWork *sharedState = &g_game_work;
    s16 effectiveSectorCount;
    s16 sectorAngle;
    s32 roundedAngle;

    effectiveSectorCount = sectorCount;
    if (sectorCount == 0) {
        effectiveSectorCount = 1;
    }
    sectorAngle = ANGLE_FULL_TURN / effectiveSectorCount;
    roundedAngle = sharedState->view.camera_rotation.parts.viewAngle + sectorAngle / 2;
    roundedAngle += ANGLE_QUARTER_TURN;
    roundedAngle -= referenceAngle;
    return (roundedAngle & ANGLE_MASK) / sectorAngle;
}
