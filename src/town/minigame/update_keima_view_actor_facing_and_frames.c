#include "shared/sprite_frame_state.h"
#include "town/player/record.h"
#include "town/scene/resource_request_data.h"
#include "shared/minigame_body.h"
#include "common.h"
#include "town/person/init/horses.h"
#include "shared/entity_objects.h"
#include "town/minigame/keima.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/minigame.h"
#include "town/data.h"
#include "slus/data.h"
#include "shared/game_work.h"

enum {
    KEIMA_VIEW_BEGIN = 0,
    KEIMA_VIEW_SET_FRAMES = 1,
    KEIMA_VIEW_WAIT_GALLOP = 2,
    KEIMA_VIEW_MOVING = 3,
    KEIMA_VIEW_STILL = 4
};

/* Keeps the race actor at the player's position, sets its facing from the player's, and picks standing or motion
 * frames by the player's speed. */
void update_keima_view_actor_facing_and_frames(KeimaPathActor *actor, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    KeimaPathActor *actor_alias = actor;
    TownPlayerRecord *player = &town_player_record;
    struct SpriteBundle **animation_resource;
    s32 magnitude;
    u8 *direction_table;

    advance_sprite_animation_and_textures(sprite);
    *position = view_reference_entity;
    actor->facing =
        (0x1400 - player->facing) & ANGLE_MASK;

    switch (actor->state) {
    case KEIMA_VIEW_BEGIN:
        actor->state++;
        return;

    case KEIMA_VIEW_SET_FRAMES:
        animation_resource = loaded_town_sprite_bundle_slots[0];
        sprite->frameTable = town_minigame_directional_frames;
        sprite->animation_resource = animation_resource;
        select_sprite_entry(sprite,
                            town_minigame_directional_frames[VIEW_DIRECTION(actor_alias->facing)],
                            0);
        actor->state++;
        /* fallthrough */
    case KEIMA_VIEW_WAIT_GALLOP:
        if (player->ride_decision_or_race_phase == KEIMA_PLAYER_GALLOPS) {
            SELECT_VIEW_FRAMES(sprite, minigame_motion_frames, actor_alias->facing);
            actor->state++;
        }
        break;

    case KEIMA_VIEW_MOVING:
        magnitude = player->speed;
        magnitude = abs(magnitude);
        if (magnitude <= 0xFFFF) {
            SELECT_VIEW_FRAMES(sprite, town_minigame_directional_frames, actor_alias->facing);
            actor->state++;
        }
        break;

    case KEIMA_VIEW_STILL:
        magnitude = player->speed;
        magnitude = abs(magnitude);
        if (magnitude > 0xFFFF) {
            direction_table = minigame_motion_frames;
            SELECT_VIEW_FRAMES(sprite, direction_table, actor_alias->facing);
            actor->state--;
        }
        break;
    }

    if (actor->state != KEIMA_VIEW_BEGIN) {
        update_racer_sprite_direction(actor_alias, actor, sprite);
    }
}
