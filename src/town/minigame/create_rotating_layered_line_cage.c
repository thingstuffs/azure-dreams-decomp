#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "town/minigame.h"

/* Draws three depth layers of a rotating four-corner effect with complementary grayscale colors. */
void create_rotating_layered_line_cage(TownCollectionSequence *effect) {
    ObjectPosition *origin;
    SVECTOR edge[2];
    SVECTOR corner[4];
    SVECTOR center;
    SpriteColor color[2];
    s32 index;
    s32 layer;

    color[0].word = COLOR_NEUTRAL;
    color[1].word = COLOR_WHITE;

    for (index = 3, origin = &view_reference_entity; index >= 0; index--) {
        s32 angle_offset = index << 10;

        corner[index].vx = origin->x.w.i + (rsin(effect->timer_or_angle + angle_offset) >> 6);
        corner[index].vy = origin->y.w.i + (rcos(effect->timer_or_angle + angle_offset) >> 6);
        corner[index].vz = origin->z.w.i - 160;
    }

    center.vx = view_reference_entity.x.w.i;
    center.vy = view_reference_entity.y.w.i;
    center.vz = view_reference_entity.z.w.i - 96;

    index = (effect->curve_strength >> 1) + 0x80;
    if (index < 0) {
        index = 0;
    } else if (index >= 0x100) {
        index = COLOR_CHANNEL_MAX;
    }

    color[1].word = index + (index << 8) + (index << 16);
    color[0].word = COLOR_WHITE - color[1].word;

    for (layer = 2; layer >= 0; layer--) {
        for (index = 3; index >= 0; index--) {
            edge[0] = edge[index + 2];
            edge[1] = edge[((index + 1) & 3) + 2];
            create_translucent_gradient_line(retire_transient_line_effect, edge, color, effect);
        }

        for (index = 3; index >= 0; index--) {
            corner[index].vz += 32;
        }
    }
}
