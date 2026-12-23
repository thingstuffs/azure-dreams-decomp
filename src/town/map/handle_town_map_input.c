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
void handle_town_map_input(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *input = &g_game_work;
    u8 *selection_ids = body->entries;
    WindowModel *display_record;
    s16 state;

    if (town_map_status != 0) {
        body->update = restore_town_map_input_state;
        return;
    }

    state = body->type_id;
    if (state == 0) {
        s32 buttons;

        body->timer--;
        if (body->timer <= 0) {
            body->timer = 0;
            if (input->pressed_buttons & PAD_SECOND(PAD_UP)) {
                position->z.w.i += 0x10;
            }
            if (input->pressed_buttons & PAD_SECOND(PAD_DOWN)) {
                position->z.w.i -= 0x10;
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
        } else {
            return;
        }
    } else if (state == 9) {
        advance_sprite_animation_and_textures(sprite);
        display_record = body->context;
        display_record->translation_x = view_reference_entity.x.w.i / 64 - 0x18;
        display_record = body->context;
        display_record->translation_y = view_reference_entity.y.w.i / 64 - 0x40;
        return;
    } else if (state == 10) {
        s32 selection_index_3;
        s32 selection_index_4;
        u8 selection_id;
        TownBuildingSlotRectangle *selection_positions;
        s32 buttons;

        advance_sprite_animation_and_textures(sprite);
        buttons = input->pressed_buttons;
        if (buttons & (PAD_RIGHT | PAD_DOWN)) {
            body->selection++;
            if (body->selection >= body->entry_count) {
                body->selection = 0;
            }
            write_town_map_resource_command(selection_ids[body->selection]);
        } else if (buttons & (PAD_UP | PAD_LEFT)) {
            body->selection--;
            if (body->selection < 0) {
                selection_index_3 = body->entry_count - 1;
                body->selection = selection_index_3;
            }
            write_town_map_resource_command(selection_ids[body->selection]);
        }

        selection_index_4 = body->selection;
        selection_positions = town_building_slot_rectangles;
        selection_id = selection_ids[selection_index_4];
        body->context->translation_x = selection_positions[selection_id].x - 0x18;

        selection_id = selection_ids[body->selection];
        display_record = body->context;
        display_record->translation_y = selection_positions[selection_id].y - 0x40;

        selection_id = selection_ids[body->selection];
        town_map_selection = selection_id;
    }

}
