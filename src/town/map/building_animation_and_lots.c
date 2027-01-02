#include "common.h"
#include "sdk/libgpu.h"
#include "shared/game_state.h"
#include "shared/object_node.h"
#include "shared/town_building_ids.h"
#include "engine/object.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/animation.h"
#include "town/map/building_grid.h"
#include "town/map/building_tiles.h"
#include "town/map/palette_frame_zero_data.h"
#include "town/map/resource.h"
#include "town/map/variant_data.h"
#include "town/menu.h"
#include "town/menu/window.h"

/* The buildings of the town map: their moving textures and palettes, and the lots that they stand on.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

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

/* Advance the animation tick and upload the selected frame to VRAM. */
void update_building_animation_frame(BuildingSelectionHandlerBody *body) {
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

/* Advance the animation tick and upload the selected texture and palette frames. */
void update_building_texture_frame(BuildingSelectionHandlerBody *body) {
    RECT *rect;
    u32 *upload_data;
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

/* Allocate a building object, install the texture and palette update, and clear its tick and selection kind. */
void create_building_texture_animator(void) {
    ObjectNodeHeader *object;
    BuildingSelectionHandlerBody *body;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        body = NODE_BODY(object);
        object->update_callback = update_building_texture_and_palette;
        body->animation_tick = 0;
        body->selection_kind = 0;
    }
}

/* Start at tick zero. Animate one texture for every entry and a palette for 0x21.
 * Entries 0x26 through 0x28 animate a second texture and a palette too. */
void create_building_animation_for_map_variant(void) {
    ObjectNodeHeader *obj;
    BuildingSelectionHandlerBody *body;
    TownBuildingRecord *entry_table;
    u8 *variant_index;
    s32 entry_kind;

    obj = alloc_flagged_object_node(0);
    if (obj != NULL) {
        body = NODE_BODY(obj);
        entry_table = town_map_variants;
        variant_index = &town_map_variant;
        body->animation_tick = 0;
        entry_kind = body->selection_kind = entry_table[variant_index[body->animation_tick]].tile_entry;

        switch (entry_kind) {
        case 0x26:
        case 0x27:
        case 0x28:
            obj->update_callback = update_building_texture_and_palette;
            break;
        case 0x21:
            obj->update_callback = update_building_texture_frame;
            break;
        default:
            obj->update_callback = update_building_animation_frame;
            break;
        }
    }
}

/* Rebuilds the script rectangle list from the default region and the buildings in lots 0 to 32, then creates the
 * entry builder. */
void rebuild_building_regions_and_spawns(void) {
    s32 region_x;
    s32 region_y;
    s32 region_width;
    s32 region_height;
    s32 slot_index;
    u8 slot_counter;
    u8 building_id;
    TownBuildingSlotRectangle *region;

    reset_script_rect_list();
    append_scaled_rect_to_script_list(63U, 0U, 16U, 16U, &default_building_region_rectangle);
    for (slot_counter = 0; slot_counter < TOWN_LOT_MONSTER_HUT; slot_counter++) {
        slot_index = slot_counter;
        building_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
        if (building_id != 0) {
            town_building_records[building_id].referenced_by_lot = 1;
            region = &town_building_slot_rectangles[slot_index];
            region_x = region->x;
            region_y = region->y;
            region_width = region->width;
            region_height = region->height;
            building_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            append_scaled_rect_to_script_list(region_x, region_y, region_width, region_height,
                                              &town_building_records[building_id].position_entry);
        }
    }
    create_town_spawn_and_camera_controller();
}

/* For nonzero building IDs in lots 0 through 32, pass the lot coordinates and tile entry to
 * apply_building_tile_entry_b and mark the building record. */
void mark_populated_building_entities(void) {
    s32 entry_index = 0;
    TownBuildingRecord *entities = town_building_records;
    TownBuildingSlotRectangle *slot_rectangle = town_building_slot_rectangles;
    u8 entity_id;

    do {
        entity_id = GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT];
        if (entity_id != 0) {
            apply_building_tile_entry_b(slot_rectangle->x, slot_rectangle->y,
                                        entities[entity_id].tile_entry);
            entity_id = GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT];
            entities[entity_id].referenced_by_lot = 1;
        }
        slot_rectangle++;
        entry_index++;
    } while (entry_index < TOWN_LOT_MONSTER_HUT);
}

/* Implements CheckBuildBuildingLand by checking pair assignments and matching land attributes. */
s32 CheckBuildBuildingLand(s32 record_key) {
    TownBuildingRecord *records_2;
    s32 key;
    TownBuildingRecord *record;
    s32 has_match;
    u32 current_id;
    u32 pending_id;
    u8 slot;
    s32 record_id;
    u8 pair_id;
    s32 slot_index;
    u8 partner_id;

    key = record_key;
    records_2 = town_building_records;
    record = records_2 + (key & 0xFF);
    has_match = 0;
    if (test_resident_bitmap_bit(record->availability_bit) == 0)
        return 0;
    switch (record->kind) {
    case BUILD_KIND_PARTNER:
    case BUILD_KIND_PARTNER_ALT: {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        pair_id = records[entry_id].partner_building_id;
        if (pair_id == 0)
            return 0;
        for (slot = 0; slot < TOWN_LOT_MONSTER_HUT; slot++) {
            if (GAME_STATE->building_slots[slot][BUILDING_SLOT_CURRENT] == pair_id &&
                GAME_STATE->building_slots[slot][BUILDING_SLOT_PENDING] != entry_id) return 1;
        }
        return 0;
    }
    case BUILD_KIND_HUT_UPGRADE: {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        partner_id = records[entry_id].partner_building_id;
        if (partner_id == 0)
            return 0;
        if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_CURRENT] == partner_id) {
            if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] != entry_id)
                return 1;
        }
        return 0;
    }
    case BUILD_KIND_VACANT_LOT: {
        s32 excluded_id = 0;
        slot = 0;
        record_id = key & 0xFF;
        do {
            slot_index = slot;
            current_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            if (current_id == record_id)
                return 0;
            pending_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_PENDING];
            if (pending_id == record_id)
                return 0;
            if (town_building_slot_rectangles[slot_index].width == town_building_records[record_id].slot_width &&
                town_building_slot_rectangles[slot_index].height == town_building_records[record_id].slot_height &&
                current_id >= TOWN_BUILDING_FIRST_VACANT_LOT) {
                excluded_id = TOWN_BUILDING_CLOSED_LOT;
                if (current_id != excluded_id && pending_id == 0)
                    has_match = 1;
            }
            slot++;
        } while (slot < TOWN_LOT_MONSTER_HUT);
        return has_match;
    }
    case 2 ... 3:
    case 5 ... 7:
    case 9 ... 15:
    default:
        break;
    }
    return 0;
}
