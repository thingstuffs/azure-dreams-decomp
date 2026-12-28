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



/* Keeps the race actor at the player's position, sets its facing from the player's, and picks standing or motion
 * frames by the player's speed. */
void update_keima_view_actor_facing_and_frames(KeimaPathActor *actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    KeimaPathActor *caller_obj = actor;
    TownPlayerRecord *state_base = &town_player_record;
    struct SpriteBundle **initial_magnitude;
    s32 magnitude;
    u8 *direction_table;

    advance_sprite_animation_and_textures(sprite);
    *position = view_reference_entity;
    actor->facing =
        (0x1400 - state_base->facing) & ANGLE_MASK;

    switch (actor->state) {
    case 0:
        actor->state++;
        return;

    case 1:
        initial_magnitude = loaded_town_sprite_bundle_slots[0];
        sprite->frameTable = town_minigame_directional_frames;
        sprite->animation_resource = initial_magnitude;
        select_sprite_entry(sprite,
            town_minigame_directional_frames[VIEW_DIRECTION(caller_obj->facing)],
            0);
        actor->state++;
        /* fallthrough */
    case 2:
        if (state_base->state == 2) {
            SELECT_VIEW_FRAMES(sprite, minigame_motion_frames, caller_obj->facing);
            actor->state++;
        }
        break;

    case 3:
        magnitude = state_base->speed;
        magnitude = abs(magnitude);
        if (0xFFFF >= magnitude) {
            SELECT_VIEW_FRAMES(sprite, town_minigame_directional_frames, caller_obj->facing);
            actor->state++;
        }
        break;

    case 4:
        magnitude = state_base->speed;
        magnitude = abs(magnitude);
        if (0xFFFF < magnitude) {
            direction_table = minigame_motion_frames;
            SELECT_VIEW_FRAMES(sprite, direction_table, caller_obj->facing);
            actor->state--;
        }
        break;
    }

    if (actor->state != 0) {
        update_racer_sprite_direction(caller_obj, actor, sprite);
    }

}
