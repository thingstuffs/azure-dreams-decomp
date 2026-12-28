#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "town/minigame/state.h"
#include "town/person.h"
#include "shared/game_state.h"
#include "town/minigame/image_labels.h"

/* Loads one of two images, chosen by storage and money, then turns the mesh on each such interaction and, every other
 * time, moves the player along Y. */
void update_turning_mesh_and_swap_picture(FixedInteractionEffectBody *self, ObjectPosition *position, LitMeshSprite *cursor_data) {
    InteractionCursorRects entries;
    s32 x_range_check;
    s32 entry_index;
    s32 target_x;
    s32 current_x;
    s32 x_distance;
    s32 next_state;

    entries = interaction_cursor_vram_rects;
    self->ticks_left--;
    switch (self->state) {
    case 0:
        entry_index = GAME_STATE->storage_items[0].kind != 0 ||
                      (u32)GAME_STATE->town_money >= 0x1388U;
        MoveImage(&entries.entries[entry_index], 0x188, 0x180);
    /* fallthrough */
    case 3:
        x_range_check = 0x3FFFFF;
        current_x = view_reference_entity.x.v;
        target_x = position->x.v;
        x_distance = abs(current_x - target_x);
        x_range_check = x_range_check < x_distance;
        if (x_range_check != 0) {
            return;
        }
        if (is_runtime_script_or_map_change_pending() == 0) {
            return;
        }
        if (check_town_target_and_callback(self) == 0) {
            return;
        }
        SD_Call(0x50B);
        self->ticks_left = 0x20;
        self->state++;
        return;

    case 1:
        if (view_reference_entity.y.v < position->y.v + 0x800000) {
            view_reference_entity.y.v += WORLD_UNITS(4);
        }
        {
            s32 cursor = (u16)cursor_data->rotation[2];
            cursor -= 0x20;
            cursor_data->rotation[2] = cursor;
        }
        if (self->ticks_left > 0) {
            return;
        }
        self->state++;
        break;

    case 2:
    case 5:
        if (is_runtime_script_or_map_change_pending() != 0 && check_town_target_and_callback(self) != 0) {
            return;
        }
        next_state = self->state;
        next_state += 1;
        next_state %= 6;
        self->state = next_state;
        return;

    case 4:
        cursor_data->rotation[2] += 0x20;
        if (self->ticks_left > 0) {
            return;
        }
        self->state++;
        break;
    }
}
