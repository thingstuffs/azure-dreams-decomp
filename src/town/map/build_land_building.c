#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"

/* BuildLandBuilding: store the selected palette and preserve the previous common palette. */
void BuildLandBuilding(s32 slot, s16 palette)
{
    s32 palette_offset = slot;

    switch (palette) {
    default:
        {
            /* BYTES: keep the literal page address; naming the slots through GAME_STATE changes the compiled code here (the unit differs). */
            u8 *state = (u8 *)0x80010000;
            s32 index = (s16)palette_offset * 2;
            u8 previous_palette;

            state[0x33A5 + index] = (u8)palette;
            previous_palette = GAME_STATE->building_palette[1][0];
            GAME_STATE->building_palette[1][0] = (u8)palette;
            GAME_STATE->building_palette[1][1] = previous_palette;
            return;
        }
    case 1:
    case 2:
    case 3:
        {
            GAME_STATE->building_slots[(s16)slot][1] = (u8)palette;
            return;
        }
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
        GAME_STATE->building_slots[33][1] = palette;
        return;
    }
}
