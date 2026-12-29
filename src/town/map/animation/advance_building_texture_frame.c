#include "common.h"
#include "sdk/libgpu.h"
#include "town/map/animation.h"
#include "town/map/palette_frame_zero_data.h"
#include "town/data.h"


/* Advance the animation tick and upload the selected texture and palette frames. */
void advance_building_texture_frame(BuildingSelectionHandlerBody *body)
{
    RECT *rect;
    void *upload_data;
    s32 palette_phase;
    s32 texture_phase;

    body->animation_tick++;
    if (body->animation_tick >= 24) {
        body->animation_tick = 0;
    }

    texture_phase = body->animation_tick % 24;
    switch (texture_phase) {
    case 0:
        rect = &building_upload_rect;
        upload_data = building_texture_frame_zero;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, upload_data);
        break;
    case 4:
    case 20:
        rect = &building_upload_rect;
        upload_data = building_texture_frame_one;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, upload_data);
        break;
    case 8:
    case 16:
        rect = &building_upload_rect;
        upload_data = building_texture_frame_two;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, upload_data);
        break;
    case 12:
        rect = &building_upload_rect;
        upload_data = building_texture_frame_three;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, upload_data);
    }

    palette_phase = body->animation_tick % 6;
    switch (palette_phase) {
    case 0:
        rect = &building_upload_rect;
        upload_data = building_palette_frame_zero;
        building_upload_rect.x = 16;
        rect->y = 449;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, upload_data);
        return;
    case 2:
        rect = &building_upload_rect;
        upload_data = building_palette_frame_one;
        building_upload_rect.x = 16;
        rect->y = 449;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, upload_data);
        return;
    case 4:
        rect = &building_upload_rect;
        upload_data = building_palette_frame_two;
        building_upload_rect.x = 16;
        rect->y = 449;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, upload_data);
    /* fallthrough */
    default:
        return;
    }
}
