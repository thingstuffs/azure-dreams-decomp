#include "common.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "slus.h"
#include "engine/script.h"
#include "town/map.h"
#include "town/map/body.h"
#include "town/menu/window.h"
#include "slus/town_map_selection_data.h"
#include "town/map/resource.h"


#include "town/map/state_data.h"
#include "shared/pad_state.h"

/* Handle input and update the object display position for its current state. */
void handle_town_map_input(TownMapBody *body, ObjectPosition *transform, SpriteFrameState *sprite) {
    GameWork *input = &g_game_work;
    u8 *entries = body->entries;
    s16 state;

    if (town_map_status != 0) {
        body->update = D_8008BED8;
        return;
    }

    state = body->type_id;
    if (state == 0) {
        u16 timer = --body->timer;
        if ((s16)timer <= 0) {
            s32 buttons;

            body->timer = 0;
            if (input->pressed_buttons & PAD_SECOND(PAD_UP)) {
                transform->z.w.i += 0x10;
            }
            if (input->pressed_buttons & PAD_SECOND(PAD_DOWN)) {
                transform->z.w.i -= 0x10;
            }

            buttons = input->pressed_buttons;
            if (buttons & PAD_CROSS) {
                town_map_status = 1;
                call_script(town_map_confirm_script);
                return;
            }
            if (buttons & PAD_CIRCLE) {
                town_map_status = 1;
                call_script(town_map_cancel_script);
                return;
            }
        }
    } else if (state == 9) {

        advance_sprite_animation_and_textures(sprite);
        body->context->translation_x = view_reference_entity.x.w.i / 64 - 0x18;
        body->context->translation_y = view_reference_entity.y.w.i / 64 - 0x40;
        return;
    } else if (state == 10) {
        s32 buttons;
        s32 entry_index;
        u8 entry_id;
        TownBuildingSlotRectangle *positions;

        advance_sprite_animation_and_textures(sprite);
        buttons = input->pressed_buttons;
        if (buttons & (PAD_RIGHT | PAD_DOWN)) {
            if (++body->selection >= body->entry_count) {
                body->selection = 0;
            }
            write_town_map_resource_command(entries[body->selection]);
        } else if (buttons & (PAD_UP | PAD_LEFT)) {
            if (--body->selection < 0) {
                body->selection = body->entry_count - 1;
            }
            write_town_map_resource_command(entries[body->selection]);
        }
        entry_index = body->selection;
        positions = town_building_slot_rectangles;
        entry_id = entries[entry_index];
        body->context->translation_x = positions[entry_id].x - 0x18;

        entry_index = body->selection;
        entry_id = entries[entry_index];
        body->context->translation_y = positions[entry_id].y - 0x40;

        entry_index = body->selection;
        town_map_selection = entries[entry_index];
    }
}
