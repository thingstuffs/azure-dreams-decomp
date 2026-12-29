#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/mandara.h"
#include "shared/object_node.h"

enum { MANDARA_CHANNEL_MASK = 0x1F };

/* Uploads Mandara's palette for this frame: the colors at source_rect blended toward those 48 entries on by frame /
 * duration, or back in the other mode; removes the effect after the last frame. */
void blend_animation_palette_and_complete(MandaraEntryEffectBody *effect)
{
    struct {
        RECT rect;
        u16 colors[256];
        s16 red[4];
        s16 green[4];
        s16 blue[4];
    } palette;
    s16 blend_frame;
    s32 row;
    s32 column;
    s32 i;
    s16 color;

    effect->frame++;
    if (effect->duration < effect->frame) {
        NODE_MARK_REMOVE(effect);
        return;
    }
    StoreImage(&effect->source_rect, (u32 *)palette.colors);
    palette.rect.x = 0x340;
    palette.rect.w = 0x80;
    palette.rect.h = 2;
    if (effect->reverse_blend == 0) {
        palette.rect.y = 0x100;
        blend_frame = effect->frame;
    } else {
        palette.rect.y = 0x102;
        blend_frame = effect->duration - effect->frame;
    }
    DrawSync(0);
    for (row = 12; row >= 0; row -= 4) {
        for (column = 15; column >= 0; column--) {
            for (i = 0; i < 2; i++) {
                color = palette.colors[row * 16 + column + i * 0x30];
                palette.red[i] = color & MANDARA_CHANNEL_MASK;
                palette.green[i] = (color >> 5) & MANDARA_CHANNEL_MASK;
                palette.blue[i] = (color >> 10) & MANDARA_CHANNEL_MASK;
            }
            palette.red[0] += (palette.red[1] - palette.red[0]) * blend_frame / effect->duration;
            palette.green[0] += (palette.green[1] - palette.green[0]) * blend_frame / effect->duration;
            palette.blue[0] += (palette.blue[1] - palette.blue[0]) * blend_frame / effect->duration;
            palette.colors[row * 16 + column] &= 0x8000;
            palette.colors[row * 16 + column] += palette.red[0] + ((palette.blue[0] << 10) + (palette.green[0] << 5));
        }
    }
    LoadImage(&palette.rect, (u32 *)palette.colors);
    DrawSync(0);
}
