#include "common.h"
#include "town/map.h"
#include "town/data.h"
#include "sdk/libgpu.h"

/* Advance the animation tick and upload the current texture and palette frames. */
void update_building_texture_and_palette(BuildingSelectionHandlerBody *body, ObjectPosition *unused_position,
                                         SpriteFrameState *unused_sprite) {
    s16 phase;
    RECT *rect;
    s32 tile_width;
    s32 tile_height;
    s32 tile_height_2;

    body->animation_tick++;
    if (body->animation_tick >= 48) {
        body->animation_tick = 0;
    }

    phase = body->animation_tick % 24;
    switch (phase) {
    case 0:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_zero);
        break;

    case 4:
    case 20:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_one);
        break;

    case 8:
    case 16:
        rect = &building_upload_rect;
        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_two);
        break;

    case 12:
        rect = &building_upload_rect;

        building_upload_rect.x = 808;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_frame_three);
        break;

    default:
        break;
    }

    phase = body->animation_tick % 16;
    switch (phase) {
    case 0:
        rect = &building_upload_rect;
        building_upload_rect.x = 816;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_backup);
        break;

    case 4:
        rect = &building_upload_rect;
        building_upload_rect.x = 816;
        rect->y = 128;
        rect->w = BUILDING_FRAME_WORDS;
        rect->h = BUILDING_FRAME_ROWS;
        LoadImage(rect, building_texture_phase_4);
        break;

    case 8:
        tile_width = BUILDING_FRAME_WORDS;
        rect = &building_upload_rect;
        building_upload_rect.x = 816;
        rect->y = 128;
        tile_height = BUILDING_FRAME_ROWS;
        rect->w = tile_width;
        rect->h = tile_height;
        LoadImage(rect, building_texture_phase_8);
        break;

    case 12:
        tile_width = BUILDING_FRAME_WORDS;
        rect = &building_upload_rect;

        building_upload_rect.x = 816;
        rect->y = 128;
        tile_height_2 = BUILDING_FRAME_ROWS;
        rect->w = tile_width;
        rect->h = tile_height_2;
        LoadImage(rect, building_texture_phase_12);
    }

    phase = body->animation_tick % 8;
    switch (phase) {
    case 0:
        rect = &building_upload_rect;
        building_upload_rect.x = 0;
        rect->y = 507;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, building_palette_backup);
        return;

    case 2:
        rect = &building_upload_rect;
        building_upload_rect.x = 0;
        rect->y = 507;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, building_palette_phase_2);
        return;

    case 4:
        rect = &building_upload_rect;
        building_upload_rect.x = 0;
        rect->y = 507;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, building_palette_phase_4);
        return;

    case 6:
        rect = &building_upload_rect;

        building_upload_rect.x = 0;
        rect->y = 507;
        rect->w = BUILDING_CLUT_COLORS;
        rect->h = 1;
        LoadImage(rect, building_palette_phase_6);
    }
}
