#include "common.h"
#include "shared/object_node.h"
#include "shared/game_state.h"
#include "town/minigame/gym.h"
#include "shared/town_handler_entries.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "slus.h"
#include "town/minigame/object.h"
#include "town/player.h"
#include "shared/disc_layout.h"

/* Update object motion, scoring, and timed state transitions. */
void update_gym_score_object(GymScoreObject *obj, ObjectPosition *motion)
{
    GymState *controller;
    s16 ticks_left;

    controller = obj->controller;
    motion->x.v += motion->velocity_x.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += motion->velocity_y.v;

    ticks_left = --obj->timer;

    switch (obj->state) {
    case GYM_OBJECT_FLY:
    case GYM_OBJECT_LAST_FLY:
    {
        s32 z;
        u16 score;
        s16 signed_score;

        if (motion->velocity_z.v < 0) {
            break;
        }

        z = motion->z.v;
        if (z > (s32)0xFFF00000) {
            if (!(controller->flags & GYM_MISSED)) {
                SD_Call(AUDIO_REFUSED);
            }
            controller->flags |= GYM_MISSED;
            obj->state = GYM_OBJECT_REMOVE;
            return;
        }
        if (z <= (s32)0xFFA00000) {
            break;
        }

        if (obj->state == GYM_OBJECT_FLY && (controller->flags & GYM_MISSED)) {
            break;
        }
        if (gym_lane_delay != 0) {
            break;
        }
        if (obj->target != gym_lane) {
            break;
        }

        SD_Call(AUDIO_THROW);
        signed_score = controller->score;
        score = controller->score;
        if (signed_score < 9999) {
            if (obj->state == GYM_OBJECT_FLY) {
                score++;
                controller->score = score;
                if ((GAME_STATE->gym_high_score << 16) < (score << 16)) {
                    GAME_STATE->gym_high_score = score;
                }
            }
        }
        if (obj->state != GYM_OBJECT_FLY) {
            obj->timer = 8;
        } else {
            obj->timer = 4;
        }
        set_player_direction_frames(throw_direction_frames);
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        motion->velocity_x.v = 0;
        obj->state++;
        return;
    }

    case GYM_OBJECT_HELD:
        if (ticks_left > 0) {
            break;
        }
        obj->timer = 8;
        motion->velocity_x.v = (0x02A00000 - motion->x.v) / obj->timer;
        motion->velocity_z.v = ((s32)0xFFC00000 - motion->z.v) / obj->timer;
        obj->state++;
        return;

    case GYM_OBJECT_RETURN:
        if (ticks_left >= 0) {
            break;
        }
        SD_Call(AUDIO_GYM_RETURN);
        obj->timer = 6;
        motion->velocity_x.v = motion->velocity_z.v = motion->velocity_y.v;
        obj->state = GYM_OBJECT_REMOVE;
        return;

    case GYM_OBJECT_FIRST:
        if (ticks_left > 0) {
            break;
        }
        obj->timer = 10;
        obj->state++;
        return;

    case GYM_OBJECT_FIRST_RISE:
    {
        ObjectPosition *target = &view_reference_entity;
        s32 target_y = target->y.v;
        s32 y = motion->y.v;
        s32 z = motion->z.v;
        s32 offset_z = z + 0x600000;
        motion->y.v = y + ((target_y - y) >> 1);
        motion->z.v = z + ((target->z.v - offset_z) >> 1);
        if (obj->timer <= 0) {
            obj->state = GYM_OBJECT_HELD;
        }
        break;
    }

    case GYM_OBJECT_LAST_HELD:
    {

        if (ticks_left > 0) {
            break;
        }

        if (GAME_STATE->gym_high_score == controller->score) {
            sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, DISC_TOWN_SOUND, TOWN_SOUND_RECORD_FROM,
                                        TOWN_SOUND_RECORD_TO);
            SD_Call(AUDIO_PLAY_CD_CUE);
            obj->timer = 7; obj->state++;
            return;
        }
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, DISC_TOWN_SOUND, TOWN_SOUND_NO_RECORD_FROM,
                                    TOWN_SOUND_NO_RECORD_TO);
        SD_Call(AUDIO_PLAY_CD_CUE);
        obj->timer = 7; obj->state++;
        return;
    }

    case GYM_OBJECT_LAST_PLACE:
    {
        s32 x;
        s32 y;
        s32 z;

        controller->flags |= GYM_LAST_DONE;
        x = motion->x.v;
        y = motion->y.v;
        z = motion->z.v;

        motion->x.v = x + ((0x03800000 - x) >> 1);
        motion->y.v = y + ((0x03C00000 - y) >> 1);
        motion->z.v = z + ((-z) >> 1);
        if (obj->timer > 0) {
            break;
        }
        obj->timer = 4;
        obj->state = GYM_OBJECT_REMOVE;
        return;
    }

    case GYM_OBJECT_REMOVE:
    {
        u16 *object_flags = &NODE_HEADER(obj)->flags;
        s32 *global_flags_ptr = &object_flag_block.flags;
        s32 updated_flags;

        *object_flags |= NODE_REMOVE;
        updated_flags = global_flags_ptr[0] | OBJECT_REMOVE_PENDING;
        global_flags_ptr[0] = updated_flags;
        if (obj->timer <= 0) {
            *object_flags |= NODE_REMOVE;
            global_flags_ptr[0] = updated_flags;
        }
        break;
    }

    default:
        break;
    }

}
