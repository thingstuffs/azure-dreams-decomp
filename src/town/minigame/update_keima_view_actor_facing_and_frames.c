#include "shared/sprite_frame_state.h"
#include "town/player/record.h"
#include "town/scene/resource_request_data.h"
#include "shared/minigame_body.h"
#include "common.h"
#include "town/person/actor_slot_global_state_g00680.h"
#include "shared/entity_objects.h"
#include "town/minigame/keima.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/minigame.h"
#include "town/data.h"
#include "slus/data.h"
#include "shared/game_work.h"



/* Updates entity state and selects direction-dependent table entries. */
void update_keima_view_actor_facing_and_frames(KeimaPathActor *object, ObjectPosition *position, SpriteFrameState *entity_data)
{
    KeimaPathActor *caller_obj = object;
    TownPlayerRecord *state_base = &scene_object_payload_alias;
    s32 state;
    s32 initial_magnitude;
    s32 magnitude;
    u8 *direction_table;

    advance_sprite_animation_and_textures(entity_data);
    *position = view_reference_entity;
    object->facing =
        (0x1400 - state_base->facing) & 0xFFF;

    state = object->state;
    switch (state) {
    case 0:
        object->state++;
        return;

    case 1:
        initial_magnitude = loaded_town_resource_attributes[0];
        entity_data->frameTable = town_minigame_directional_frames;
        entity_data->animation_resource = initial_magnitude;
        select_sprite_entry(entity_data,
            town_minigame_directional_frames[((g_game_work.view.camera_rotation.parts.viewAngle +
                caller_obj->facing + 0x100) >> 9) & 7],
            0);
        object->state++;
        /* fallthrough */
    case 2:
        if (state_base->state == 2) {
            entity_data->frameTable = minigame_motion_frames;
            select_sprite_entry(entity_data,
                minigame_motion_frames[((g_game_work.view.camera_rotation.parts.viewAngle +
                    caller_obj->facing + 0x100) >> 9) & 7],
                0);
            object->state++;
        }
        break;

    case 3:
        magnitude = state_base->speed;
        magnitude = abs(magnitude);
        if (0xFFFF >= magnitude) {
            entity_data->frameTable = town_minigame_directional_frames;
            select_sprite_entry(entity_data,
                town_minigame_directional_frames[((g_game_work.view.camera_rotation.parts.viewAngle + caller_obj->facing + 0x100) >> 9) & 7],
                0);
            object->state++;
        }
        break;

    case 4:
        magnitude = state_base->speed;
        magnitude = abs(magnitude);
        if (0xFFFF < magnitude) {
            direction_table = minigame_motion_frames;
            entity_data->frameTable = direction_table;
            select_sprite_entry(entity_data,
                direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + caller_obj->facing + 0x100) >> 9) & 7],
                0);
            object->state--;
        }
        break;
    }

    if (object->state != 0) {
        update_directional_record(caller_obj, object, entity_data);
    }

    return;
}
