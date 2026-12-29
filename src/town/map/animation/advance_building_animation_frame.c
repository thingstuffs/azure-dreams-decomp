#include "common.h"
#include "sdk/libgpu.h"
#include "town/map/animation.h"
#include "town/data.h"

/* Advance the animation tick and upload the selected frame to VRAM. */
void advance_building_animation_frame(BuildingSelectionHandlerBody *body) {
    RECT *rect;

    body->animation_tick++;
    if (body->animation_tick >= 24) {
        body->animation_tick = 0;
    }

    switch (body->animation_tick % 24) {
    case 0:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_zero);
        return;

    case 4:
    case 20:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_one);
        return;

    case 8:
    case 16:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_two);
        return;

    case 12:
        rect = &building_upload_rect;

        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_three);
    }
}
