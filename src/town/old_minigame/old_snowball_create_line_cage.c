#include "common.h"
#include "town/scene/animation.h"
#include "town/scene/collection.h"
#include "town/devkit/old_minigame_imports.h"
/* Draw three stacked rotating square outlines with complementary grayscale colors. */
void old_snowball_create_line_cage(TownCollectionSequence *sequence) {
    u16 *origin;
    SVECTOR edge[2];
    SVECTOR corner[4];
    SVECTOR center;
    SpriteColor color[2];
    s32 corner_index_or_shade;
    s32 layer;

    color[0].word = COLOR_NEUTRAL;
    color[1].word = COLOR_WHITE;
    for (corner_index_or_shade = 3, origin = town_motion_state_integer_position_alias; corner_index_or_shade >= 0;
         corner_index_or_shade--) {
        s32 angle_offset = corner_index_or_shade << 10;
        s32 x;
        s32 y;

        x = old_minigame_rsin(sequence->timer_or_angle + angle_offset);
        corner[corner_index_or_shade].vx = (x = (x >> 6) + origin[0]);
        y = old_minigame_rcos(sequence->timer_or_angle + angle_offset);
        corner[corner_index_or_shade].vy = (y = (y >> 6) + origin[2]);
        corner[corner_index_or_shade].vz = origin[4] - 160;
    }
    origin = town_motion_state_integer_position_alias;
    center.vx = origin[0];
    center.vy = origin[2];
    center.vz = origin[4] - 96;
    corner_index_or_shade = (sequence->curve_strength >> 1) + 0x80;
    if (corner_index_or_shade < 0)
        corner_index_or_shade = 0;
    else if (corner_index_or_shade >= 0x100)
        corner_index_or_shade = COLOR_CHANNEL_MAX;
    color[1].word = corner_index_or_shade + (corner_index_or_shade << 8) + (corner_index_or_shade << 16);
    color[0].word = COLOR_WHITE - color[1].word;
    for (layer = 2; layer >= 0; layer--) {
        for (corner_index_or_shade = 3; corner_index_or_shade >= 0; corner_index_or_shade--) {
            edge[0] = corner[corner_index_or_shade];
            edge[1] = corner[(corner_index_or_shade + 1) & 3];
            old_snowball_create_line(old_snowball_retire_transient_line, edge, color, sequence);
        }
        for (corner_index_or_shade = 3; corner_index_or_shade >= 0; corner_index_or_shade--)
            corner[corner_index_or_shade].vz += 32;
    }
}
