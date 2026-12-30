#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "town/minigame/state.h"
#include "town/minigame/object.h"
#include "town/person.h"
#include "shared/game_state.h"
#include "town/minigame/image_labels.h"
#include "shared/item_ids.h"

enum { CURSOR_STATE_COUNT = 6 };

/* Turn the mesh by one interaction and back by the next. Before the first turn, choose the picture by storage and
 * money; during it, add 4 to the player's Y per tick while it is less than the mesh's Y plus 128. */
void update_turning_mesh_and_swap_picture(TurningMeshBody *self, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    InteractionCursorRects entries;
    s32 x_range_check;
    s32 entry_index;
    s32 target_x;
    s32 current_x;
    s32 x_distance;
    s32 next_state;

    entries = interaction_cursor_vram_rects;
    self->countdown--;
    switch (self->phase) {
    case TURNING_MESH_REFRESH_AND_WAIT:
        entry_index = GAME_STATE->storage_items[0].kind != ITEM_KIND_NONE ||
                      (u32)GAME_STATE->town_money >= 0x1388U;
        MoveImage(&entries.entries[entry_index], 0x188, 0x180);
    /* fallthrough */
    case TURNING_MESH_WAIT_RETURN:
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
        SD_Call(AUDIO_PUSH);
        self->countdown = 0x20;
        self->phase++;
        return;

    case TURNING_MESH_TURN_NEGATIVE:
        if (view_reference_entity.y.v < position->y.v + 0x800000) {
            view_reference_entity.y.v += WORLD_UNITS(4);
        }
        {
            s32 rotation_z = (u16)mesh_sprite->rotation[2];
            rotation_z -= 0x20;
            mesh_sprite->rotation[2] = rotation_z;
        }
        if (self->countdown > 0) {
            return;
        }
        self->phase++;
        break;

    case TURNING_MESH_WAIT_RELEASE:
    case TURNING_MESH_WAIT_RESET:
        if (is_runtime_script_or_map_change_pending() != 0 && check_town_target_and_callback(self) != 0) {
            return;
        }
        next_state = self->phase;
        next_state += 1;
        next_state %= CURSOR_STATE_COUNT;
        self->phase = next_state;
        return;

    case TURNING_MESH_TURN_POSITIVE:
        mesh_sprite->rotation[2] += 0x20;
        if (self->countdown > 0) {
            return;
        }
        self->phase++;
        break;
    }
}
