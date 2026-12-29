#include "common.h"
#include "town/scene/animation.h"
#include "town/scene/collection.h"
#include "town/devkit/old_minigame_imports.h"
/* Draw three stacked rotating square outlines with complementary grayscale colors. */
void old_snowball_create_line_cage(TownCollectionSequence *sequence)
{
    u16 *origin;
    SVECTOR edge[2];
    SVECTOR corner[4];
    SVECTOR center;
    SpriteColor color[2];
    s32 index_or_shade;
    s32 layer;

    color[0].word = COLOR_NEUTRAL;
    color[1].word = 0x00FFFFFF;
    for (index_or_shade = 3, origin = town_motion_state_integer_position_alias; index_or_shade >= 0; index_or_shade--) {
        s32 angle_offset = index_or_shade << 10;
        s32 x;
        s32 y;

        x = rsin_8006A3A4(sequence->timer_or_angle + angle_offset);
        corner[index_or_shade].vx = (x = (x >> 6) + origin[0]);
        y = rcos_8006A470(sequence->timer_or_angle + angle_offset);
        corner[index_or_shade].vy = (y = (y >> 6) + origin[2]);
        corner[index_or_shade].vz = origin[4] - 0xA0;
    }
    origin = town_motion_state_integer_position_alias;
    center.vx = origin[0];
    center.vy = origin[2];
    center.vz = origin[4] - 0x60;
    index_or_shade = (sequence->angle_step >> 1) + 0x80;
    if (index_or_shade < 0)
        index_or_shade = 0;
    else if (index_or_shade >= 0x100)
        index_or_shade = 0xFF;
    color[1].word = index_or_shade + (index_or_shade << 8) + (index_or_shade << 16);
    color[0].word = 0x00FFFFFF - color[1].word;
    for (layer = 2; layer >= 0; layer--) {
        for (index_or_shade = 3; index_or_shade >= 0; index_or_shade--) {
            edge[0] = corner[index_or_shade];
            edge[1] = corner[(index_or_shade + 1) & 3];
            old_snowball_create_line(old_snowball_retire_transient_line, edge, color, sequence);
        }
        for (index_or_shade = 3; index_or_shade >= 0; index_or_shade--)
            corner[index_or_shade].vz += 0x20;
    }
}
