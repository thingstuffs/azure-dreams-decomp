#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/collection.h"
#include "town/minigame/snowball.h"
#include "shared/position_views.h"
#include "shared/dungeon_trail_views.h"
#include "shared/object_node.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"
#define AZ_FOREIGN_LOCAL_SD_CALL_80058F88
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/direction.h"
#undef AZ_FOREIGN_LOCAL_SD_CALL_80058F88

void SD_Call_80058F88();         /* SD_Call_80058F88 is SD_Call(int). It is declared without a prototype because the extra arguments passed to it are needed to match. */
typedef struct CollectionLineSpawnData {
    SVECTOR points[2];
    SpriteColor colors[2];
    u8 pad_18[0x10];
} CollectionLineSpawnData;

/* Advances the animation and item collection sequence and clamps its position. */
void old_snowball_update_controller(TownCollectionSequence *sequence) {
    TextGlyphBody record_params;
    CollectionLineSpawnData line_params;
    s32 sound;
    s16 state;
    s32 speed_magnitude;
    s32 angle_magnitude;
    u16 center_y;
    s32 angle;
    s32 orbit_offset;
    s32 cosine;
    s16 *round_counts;
    s32 height_or_index;
    s32 coord_delta;
    ObjectNodeHeader *owner;
    u16 item_flags;
    u16 round_flags;
    u16 start_x;
    u16 start_y;
    u16 finish_flags;
    ObjectNodeHeader *item;
    SnowballTargetBody *target;
    ObjectPosition *position;
    ObjectPosition *item_position;
    s16 *position_x;
    TownPlayerRecord *work;
    TownCollectionActor *actor;
    s32 direction_flags;
    s32 saved_flags;
    s32 round_index;
    char *record_addr;
    s16 *round_count_addr;
    u16 next_state;
    s32 eased_y;

    owner = sequence->owner;
    state = sequence->state;
    position = owner->position;
    work = &devkit_player_record;
    actor = NODE_BODY(owner);
    switch (state) {
    case 0:
        start_x = town_motion_state.x.w.i;
        sequence->saved_x = start_x;
        start_y = town_motion_state.y.w.i;
        sequence->timer_or_angle = 4;
        sequence->state = 1;
        sequence->saved_y = start_y;
        town_motion_state.velocity_z.v = -0x200000;
        town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = -0x200000;
        work->action_callback = invoke_object_state_callback_802483B8;
        work->sub_callback = fall_to_ground_height;

    /* fallthrough */
    case 1:
        work->facing = (work->facing + ANGLE_STEP) & ANGLE_MASK;
        sequence->timer_or_angle--;
        if (sequence->timer_or_angle <= 0) {
            sequence->timer_or_angle = 0x10;
            sequence->state = 2;
            town_motion_state.velocity_x.v = ((0x420 - sequence->saved_x)
                << 0x10) / sequence->timer_or_angle;
            town_motion_state.velocity_y.v = ((0x460 - sequence->saved_y)
                << 0x10) / sequence->timer_or_angle;
            town_motion_state.velocity_z.v = -0xC0000;
        }
        break;

    case 2:
        position_x = &town_motion_state.x.w.i;
        work->facing = (work->facing + ANGLE_STEP) & ANGLE_MASK;
        if (*position_x < 0x420) {
            *position_x = 0x420;
        }
        sequence->timer_or_angle--;
        if (sequence->timer_or_angle <= 0) {
            town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = 0;
            sequence->state = 3;
        }
        break;

    case 3:
    {
        s32 *position_y = &town_motion_state.y.v;
        s32 current_y = *position_y;

        if (current_y <= 0x44FFFFF) {
            eased_y = ((0x4500000 - current_y) >> 1) + current_y;
            *position_y = eased_y;
        }
        current_y = *position_y;
        if (current_y > 0x4700000) {
            eased_y = ((0x4700000 - current_y) >> 1) + current_y;
            *position_y = eased_y;
        }
        position = &town_motion_state;
        work->facing = (work->facing + ANGLE_STEP) & ANGLE_MASK;
        height_or_index = func_8025E01C(position);
        if (!(town_motion_state.z.w.i < height_or_index)) {
            if (work->facing == ANGLE_HALF_TURN) {
                sequence->state = 4;
                old_snowball_create_targets(sequence);
                initialize_scene_action_record_80244660(work, position, &devkit_reference_tile_object);
            }
        }
        break;
    }

    case 4:
        if (actor->state == 7) {
            sequence->state = 5;
        }
        break;

    case 5:
        angle = work->facing;
        if (angle > ANGLE_HALF_TURN) {
            work->facing -= ANGLE_STEP;
        } else if (angle < ANGLE_HALF_TURN) {
            work->facing += ANGLE_STEP;
        }
        if ((service_script_controller_80052374(angle) == 0) && (actor->state == 8)) {
            work->facing = ANGLE_HALF_TURN;
            stop_scene_player_and_defer_action_setup_80244588();
            apply_global_scene_value_802445FC(devkit_movement_interaction_direction_frames);
            sequence->saved_x = town_motion_state.x.w.i;
            center_y = town_motion_state.y.w.i;
            sequence->angle = 0;
            sequence->flags &= 0x7FFF;
            sequence->state = 6;
            sequence->saved_y = center_y;
        }
        break;

    case 6:
        if ((s16) sequence->flags & 0x8000) {
            sequence->angle -= 0x20;
        } else {
            sequence->angle += 0x20;
        }
        angle_magnitude = sequence->angle;
        if (angle_magnitude < 0) {
            angle_magnitude = 0 - angle_magnitude;
        }
        if (angle_magnitude >= 0x200) {
            direction_flags = (s16) sequence->flags;
            saved_flags = direction_flags;
            direction_flags &= 0x8000;
            if (direction_flags) {
                direction_flags = saved_flags & 0x7FFF;
            } else {
                direction_flags = saved_flags | 0x8000;
            }
            sequence->flags = direction_flags;
        }
        line_params.points[0].vz = line_params.points[1].vz = 0;
        line_params.points[0].vx = sequence->saved_x;
        line_params.points[0].vy = sequence->saved_y;
        orbit_offset = rsin_8006A3A4(sequence->angle) / 24;
        line_params.points[1].vx = sequence->saved_x + orbit_offset;
        cosine = rcos_8006A470(sequence->angle);
        orbit_offset = cosine / 24;
        line_params.colors[0].word = line_params.colors[1].word = 0x202020;
        line_params.points[1].vy = sequence->saved_y - orbit_offset;
        if (actor->state == 9) {
            stop_scene_player_and_defer_action_setup_80244588();
            apply_global_scene_value_802445FC(devkit_movement_interaction_direction_frames);
            old_snowball_create_line(&old_snowball_retire_last_line, line_params.points, line_params.colors, sequence);
            sequence->timer_or_angle = 0x200;
            sequence->angle_step = 0;
            sequence->state = 7;
            sequence->flags &= 0x7FFF;
            break;
        }
        old_snowball_create_line(&old_snowball_retire_transient_line, line_params.points, line_params.colors, sequence);
        break;

    case 7:
        if ((s16) sequence->flags & 0x8000) {
            sequence->angle_step -= 4;
        } else {
            sequence->angle_step += 4;
        }
        speed_magnitude = sequence->angle_step;
        if (speed_magnitude < 0) {
            speed_magnitude = 0 - speed_magnitude;
        }
        if (speed_magnitude >= 0x100) {
            direction_flags = (s16) sequence->flags;
            saved_flags = direction_flags;
            direction_flags &= 0x8000;
            if (direction_flags) {
                direction_flags = saved_flags & 0x7FFF;
            } else {
                direction_flags = saved_flags | 0x8000;
            }
            sequence->flags = direction_flags;
        }
        sequence->timer_or_angle = ((sequence->timer_or_angle
            + sequence->angle_step + ANGLE_FULL_TURN) & ANGLE_MASK);
        old_snowball_create_line_cage(sequence);
        if (actor->state == 0xA) {
            initialize_town_context_action_802441A4();
            work->action_callback = update_actor_interaction_actions_80243A38;
            round_index = sequence->round_index;
            record_params.y = 0xB6;
            record_params.blend_mode = 3;
            record_params.color = COLOR_NEUTRAL;
            record_params.clut = CLUT_ID(0, 498);
            record_params.x = (round_index * 0x10) + 0x64;
            /* NOTE: record_params is not initialised here, so this clears bit 0 of whatever stale stack word retail leaves
             * in flags; the other bits keep that stale value too. */
            record_params.flags &= 0xFFFE;
            record_addr = collection_round_score_texts[sequence->round_index];
            record_params.text = record_addr;
            round_count_addr = &collection_round_item_counts[sequence->round_index];
            record_params.state = 0;
            record_params.owner = sequence;
            record_params.value = round_count_addr;
            old_minigame_create_text(&old_snowball_update_round_text, &record_params);
            sequence->state = 8;
        }
        break;

    case 8:
        round_counts = collection_round_item_counts;
        for (height_or_index = 7; height_or_index >= 0; height_or_index--) {
            item = sequence->targets[height_or_index];
            target = NODE_BODY(item);
            item_flags = target->flags;
            item_position = item->position;
            if (!(item_flags & 3)) {
                s32 distance_x;

                distance_x = __builtin_abs(item_position->x.w.i - position->x.w.i);
                coord_delta = __builtin_abs(item_position->y.w.i - position->y.w.i);
                if ((distance_x + coord_delta) < 0x20) {
                    target->flags = item_flags | 1;
                    round_counts[sequence->round_index]++;
                    sound = 0x703;
                    if (round_counts[sequence->round_index] < 7) {
                        sound = 0x702;
                    }
                    SD_Call_80058F88(sound, item, item_flags);
                }
            }
        }
        if (actor->state == 0xB) {
            sequence->timer_or_angle = 0x1E;
            sequence->state = 9;
        }
        break;

    case 9:
        sequence->timer_or_angle--;
        if (sequence->timer_or_angle <= 0) {
            sequence->state = 0xA;
        }
        break;

    case 0xA:
        round_flags = sequence->flags;
        if (round_flags & 2) {
            sequence->flags = round_flags & 0xFFFD;
            initialize_town_context_action_802441A4();
            sequence->round_index++;
            if (sequence->round_index == 8) {
                sequence->timer_or_angle = 0x1E;
                sequence->state = 0xFF;
                break;
            }
            old_snowball_create_targets(sequence);
            sequence->state = 4;
        }
        break;

    case 0xFF:
        sequence->timer_or_angle--;
        if (sequence->timer_or_angle <= 0) {
            next_state = sequence->state;
            finish_flags = sequence->flags;
            next_state++;
            finish_flags |= TOWN_COLLECTION_FINISHED;
            sequence->flags = finish_flags;
            sequence->state = next_state;
        }
        break;

    case 0x100:
        {
            u16 *flags = &NODE_HEADER(sequence)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= 0x8000;
        break;
    }

    if (sequence->state >= 4) {
        if (town_motion_state.x.v <= 0x03CFFFFF) {
            town_motion_state.x.v = 0x03D00000;
        }
        if (town_motion_state.y.v <= 0x044FFFFF) {
            town_motion_state.y.v = 0x04500000;
        }
        if (town_motion_state.x.v > 0x04700000) {
            town_motion_state.x.v = 0x04700000;
        }
        if (town_motion_state.y.v > 0x04700000) {
            town_motion_state.y.v = 0x04700000;
        }
    }
}
