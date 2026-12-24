#include "common.h"
#include "town/scene/animation.h"
#include "town/scene/collection.h"
#include "town/devkit/old_minigame_imports.h"
/* Draw three stacked rotating square outlines with complementary grayscale colors. */
void draw_rotating_collection_frame(TownCollectionSequence *sequence)
{
    u16 *origin;
    CollectionLineVector edge[2];
    CollectionLineVector corner[4];
    CollectionLineVector center;
    SpriteColor color[2];
    s32 index;
    s32 layer;

    color[0].word = 0x00808080;
    color[1].word = 0x00FFFFFF;
    for (index = 3, origin = town_motion_state_integer_position_alias; index >= 0; index--) {
        s32 angle_offset = index << 10;
        s32 x;
        s32 y;

        x = rsin_8006A3A4(sequence->timer_or_angle + angle_offset);
        corner[index].x = (x = (x >> 6) + origin[0]);
        y = rcos_8006A470(sequence->timer_or_angle + angle_offset);
        corner[index].y = (y = (y >> 6) + origin[2]);
        corner[index].z = origin[4] - 0xA0;
    }
    origin = town_motion_state_integer_position_alias;
    center.x = origin[0];
    center.y = origin[2];
    center.z = origin[4] - 0x60;
    index = (sequence->angle_step >> 1) + 0x80;
    if (index < 0)
        index = 0;
    else if (index >= 0x100)
        index = 0xFF;
    color[1].word = index + (index << 8) + (index << 16);
    color[0].word = 0x00FFFFFF - color[1].word;
    for (layer = 2; layer >= 0; layer--) {
        for (index = 3; index >= 0; index--) {
            edge[0] = corner[index];
            edge[1] = corner[(index + 1) & 3];
            create_object_from_pairs_and_words(raise_object_flag_when_zero, edge, color, sequence);
        }
        for (index = 3; index >= 0; index--)
            corner[index].z += 0x20;
    }
}
