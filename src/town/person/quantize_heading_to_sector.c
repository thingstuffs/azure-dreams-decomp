#include "common.h"
#include "shared/game_work.h"
#include "town/person.h"

/*
 * Quantizes the wrapped angle from the shared heading plus a quarter turn into sectors.
 *
 * g_game_work: shared state table (own view here); only the s16 field at +0xC8 is read via this
 * view.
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
