#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/collection.h"
#include "town/minigame/snowball.h"
#include "shared/position_views.h"
#include "shared/dungeon_trail_views.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/direction.h"
#include "sdk/abs.h"
#include "shared/object_flags.h"
#include "engine/text.h"

enum {
    SNOWBALL_START_X = 0x420,
    SNOWBALL_START_Y = 0x460,
    SNOWBALL_MIN_X = 0x3D0,
    SNOWBALL_MAX_X = 0x470,
    SNOWBALL_MIN_Y = 0x450,
    SNOWBALL_MAX_Y = 0x470,

    SNOWBALL_TWIRL_TICKS = 4,
    SNOWBALL_FLIGHT_TICKS = 16,
    SNOWBALL_ROUND_PAUSE = 30,
    SNOWBALL_END_DELAY = 30,

    SNOWBALL_AIM_STEP = 0x20,
    SNOWBALL_CURVE_STEP = 4,
    SNOWBALL_CURVE_LIMIT = 0x100,
    SNOWBALL_ROUNDS = 8,
    SNOWBALL_TARGETS = 8,
    SNOWBALL_HIT_DISTANCE = 32,

    SNOWBALL_SCORE_X = 0x64,
    SNOWBALL_SCORE_Y = 0xB6,
    SNOWBALL_COLUMN_WIDTH = 16,

    SNOWBALL_HIT_SOUND_CHANGE = 7,
    SNOWBALL_HIT_SOUND = 0x702,
    SNOWBALL_LAST_TWO_HITS_SOUND = 0x703
};

/* SnowballTargetBody.flags. A standing target reacts to bit 0 by starting its hit animation.
 * Either low bit prevents scoring. The purpose of bit 1 is unknown. */
enum {
    SNOWBALL_TARGET_SCORED = 1,
    SNOWBALL_NO_SCORE_MASK = SNOWBALL_TARGET_SCORED | 2
};

static __inline__ s32 tick_snowball_countdown(TownCollectionSequence *sequence) {
    sequence->timer_or_angle--;
    return sequence->timer_or_angle <= 0;
}

static __inline__ void stop_player_and_set_interaction_frames(void) {
    old_minigame_stop_scene_player_and_defer_action_setup();
    old_minigame_set_player_direction_frames(devkit_movement_interaction_direction_frames);
}

static __inline__ s16 next_twirl_facing(s16 facing) {
    return (facing + ANGLE_STEP) & ANGLE_MASK;
}

/* Both choices sweep back and forth. The first sets the heading and the second sets the curve. */
static __inline__ void step_snowball_marker(TownCollectionSequence *sequence, s16 *value, s32 step) {
    if ((s16)sequence->flags & TOWN_COLLECTION_SWING_BACK) {
        *value -= step;
    } else {
        *value += step;
    }
}

static __inline__ void reverse_snowball_sweep_at_limit(TownCollectionSequence *sequence, s32 value, s32 limit) {
    if (abs(value) >= limit) {
        if ((s16)sequence->flags & TOWN_COLLECTION_SWING_BACK) {
            sequence->flags &= ~TOWN_COLLECTION_SWING_BACK;
        } else {
            sequence->flags |= TOWN_COLLECTION_SWING_BACK;
        }
    }
}

/* Run one tick of the older snowball game. The actor takes the three Circle presses
 * and rolls down the lane. The controller follows its state and scores each round. */
void old_snowball_update_controller(TownCollectionSequence *sequence) {
    TextGlyphBody score;

    /* BYTES: Separate locals for ground height and target slot compile to other code. */
    s32 height_or_slot;
    ObjectNodeHeader *actor_node = sequence->actor_node;
    ObjectPosition *actor_position = actor_node->position;
    TownPlayerRecord *player = &devkit_player_record;
    TownCollectionActor *actor = NODE_BODY(actor_node);

    switch (sequence->state) {
    case SNOWBALL_BEGIN:
        /* Save the takeoff point so the opening spin does not change the flight calculation. */
        sequence->saved_x = town_motion_state.x.w.i;
        sequence->saved_y = town_motion_state.y.w.i;
        sequence->timer_or_angle = SNOWBALL_TWIRL_TICKS;
        sequence->state = SNOWBALL_TWIRL;
        town_motion_state.velocity_z.v = WORLD_UNITS(-32);
        town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = WORLD_UNITS(-32);
        player->action_callback = old_minigame_invoke_object_state_callback;
        player->sub_callback = apply_gravity_and_clamp_to_surface;
        /* Fall through for the first turn. */
    case SNOWBALL_TWIRL:
        player->facing = next_twirl_facing(player->facing);
        if (!tick_snowball_countdown(sequence)) {
            break;
        }
        sequence->timer_or_angle = SNOWBALL_FLIGHT_TICKS;
        sequence->state = SNOWBALL_TWIRL_ACROSS;
        town_motion_state.velocity_x.v =
            WORLD_UNITS(SNOWBALL_START_X - sequence->saved_x) / sequence->timer_or_angle;
        town_motion_state.velocity_y.v =
            WORLD_UNITS(SNOWBALL_START_Y - sequence->saved_y) / sequence->timer_or_angle;
        town_motion_state.velocity_z.v = WORLD_UNITS(-12);
        break;

    case SNOWBALL_TWIRL_ACROSS:
        player->facing = next_twirl_facing(player->facing);
        if (town_motion_state.x.w.i < SNOWBALL_START_X) {
            town_motion_state.x.w.i = SNOWBALL_START_X;
        }
        if (!tick_snowball_countdown(sequence)) {
            break;
        }
        town_motion_state.velocity_x.v = town_motion_state.velocity_y.v = 0;
        sequence->state = SNOWBALL_TWIRL_LAND;
        break;

    case SNOWBALL_TWIRL_LAND:
        /* Ease Y toward the starting area while the player spins into position. */
        if (town_motion_state.y.v < WORLD_UNITS(SNOWBALL_MIN_Y)) {
            town_motion_state.y.v += (WORLD_UNITS(SNOWBALL_MIN_Y) - town_motion_state.y.v) >> 1;
        }
        if (town_motion_state.y.v > WORLD_UNITS(SNOWBALL_MAX_Y)) {
            town_motion_state.y.v += (WORLD_UNITS(SNOWBALL_MAX_Y) - town_motion_state.y.v) >> 1;
        }
        player->facing = next_twirl_facing(player->facing);
        height_or_slot = func_8025E01C(&town_motion_state);
        if (town_motion_state.z.w.i < height_or_slot) {
            break;
        }
        if (player->facing != ANGLE_HALF_TURN) {
            break;
        }
        sequence->state = SNOWBALL_PICK_UP;
        old_snowball_create_targets(sequence);
        old_minigame_start_player_standing(player, &town_motion_state, &devkit_reference_tile_object);
        break;

    case SNOWBALL_PICK_UP:
        if (actor->state == SNOWBALL_ACTOR_CARRY_STAND) {
            sequence->state = SNOWBALL_STAND;
        }
        break;

    case SNOWBALL_STAND:
    {
        s32 previous_facing = player->facing;

        if (previous_facing > ANGLE_HALF_TURN) {
            player->facing -= ANGLE_STEP;
        } else if (previous_facing < ANGLE_HALF_TURN) {
            player->facing += ANGLE_STEP;
        }

        /* After the first press, use the standing position as the origin of the aim line. */
        if (old_minigame_is_runtime_script_or_map_change_pending(previous_facing) != 0 ||
            actor->state != SNOWBALL_ACTOR_CARRY_AIM) {
            break;
        }
        player->facing = ANGLE_HALF_TURN;
        stop_player_and_set_interaction_frames();
        sequence->saved_x = town_motion_state.x.w.i;
        sequence->saved_y = town_motion_state.y.w.i;
        sequence->angle = 0;
        sequence->flags &= ~TOWN_COLLECTION_SWING_BACK;
        sequence->state = SNOWBALL_AIM;
        break;
    }

    case SNOWBALL_AIM:
    {
        SVECTOR points[2];
        SpriteColor colors[2];
        s32 cosine;

        /* The second press fixes the heading shown by the line. */
        step_snowball_marker(sequence, &sequence->angle, SNOWBALL_AIM_STEP);
        reverse_snowball_sweep_at_limit(sequence, sequence->angle, ANGLE_STEP);

        points[0].vz = points[1].vz = 0;
        points[0].vx = sequence->saved_x;
        points[0].vy = sequence->saved_y;
        points[1].vx = sequence->saved_x + old_minigame_rsin(sequence->angle) / 24;
        cosine = old_minigame_rcos(sequence->angle);
        colors[0].word = colors[1].word = SNOWBALL_AIM_LINE_GRAY;
        points[1].vy = sequence->saved_y - cosine / 24;

        if (actor->state == SNOWBALL_ACTOR_CARRY_CURVE) {
            stop_player_and_set_interaction_frames();
            old_snowball_create_line(old_snowball_retire_last_line, points, colors, sequence);

            /* The countdown field now holds the rotation of the cage. */
            sequence->timer_or_angle = ANGLE_STEP;
            sequence->angle_step = 0;
            sequence->state = SNOWBALL_CURVE;
            sequence->flags &= ~TOWN_COLLECTION_SWING_BACK;
        } else {
            old_snowball_create_line(old_snowball_retire_transient_line, points, colors, sequence);
        }
        break;
    }

    case SNOWBALL_CURVE:
        /* The cage previews the curve. The third press locks in the rate used to turn the actor. */
        step_snowball_marker(sequence, &sequence->angle_step, SNOWBALL_CURVE_STEP);
        reverse_snowball_sweep_at_limit(sequence, sequence->angle_step, SNOWBALL_CURVE_LIMIT);

        sequence->timer_or_angle =
            (sequence->timer_or_angle + sequence->angle_step + ANGLE_FULL_TURN) & ANGLE_MASK;
        old_snowball_create_line_cage(sequence);

        if (actor->state != SNOWBALL_ACTOR_ROLL) {
            break;
        }
        old_minigame_return_town_player_to_standing();
        player->action_callback = old_minigame_update_actor_interaction_actions;

        /* Link this column of the scoreboard to the live hit count. */
        score.x = SNOWBALL_SCORE_X + sequence->round_index * SNOWBALL_COLUMN_WIDTH;
        score.y = SNOWBALL_SCORE_Y;
        score.blend_mode = BLEND_RATE_ADD_QUARTER;
        score.color = COLOR_NEUTRAL;
        score.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
        /* Only the blend bit is cleared here. The other flags and the timer are never set and keep what the stack held. */
        score.flags &= ~TEXT_SEMI_TRANS;
        score.text = collection_round_score_texts[sequence->round_index];
        score.number = &collection_round_item_counts[sequence->round_index];
        score.state = 0;
        score.owner = sequence;
        old_minigame_create_text(old_snowball_update_round_text, &score);
        sequence->state = SNOWBALL_ROLL;
        break;

    case SNOWBALL_ROLL:
        /* Count each target once if its Manhattan distance from the actor is less than half a tile. */
        for (height_or_slot = SNOWBALL_TARGETS - 1; height_or_slot >= 0; height_or_slot--) {
            ObjectNodeHeader *target_node = sequence->targets[height_or_slot];
            SnowballTargetBody *target = NODE_BODY(target_node);
            u16 target_flags = target->flags;
            ObjectPosition *target_position = target_node->position;
            s32 dx;
            s32 dy;

            if (target_flags & SNOWBALL_NO_SCORE_MASK) {
                continue;
            }
            dx = abs(target_position->x.w.i - actor_position->x.w.i);
            dy = abs(target_position->y.w.i - actor_position->y.w.i);
            if (dx + dy >= SNOWBALL_HIT_DISTANCE) {
                continue;
            }

            target->flags = target_flags | SNOWBALL_TARGET_SCORED;
            collection_round_item_counts[sequence->round_index]++;
            if (collection_round_item_counts[sequence->round_index] < SNOWBALL_HIT_SOUND_CHANGE) {
                old_minigame_SD_Call(SNOWBALL_HIT_SOUND);
            } else {
                old_minigame_SD_Call(SNOWBALL_LAST_TWO_HITS_SOUND);
            }
        }

        if (actor->state == SNOWBALL_ACTOR_RETURN) {
            sequence->timer_or_angle = SNOWBALL_ROUND_PAUSE;
            sequence->state = SNOWBALL_ROLLED;
        }
        break;

    case SNOWBALL_ROLLED:
        if (tick_snowball_countdown(sequence)) {
            sequence->state = SNOWBALL_NEXT_ROUND;
        }
        break;

    case SNOWBALL_NEXT_ROUND:
        /* Wait for the actor to return to the side of the lane before replacing the targets. */
        if (!(sequence->flags & TOWN_COLLECTION_THROW_DONE)) {
            break;
        }
        sequence->flags &= ~TOWN_COLLECTION_THROW_DONE;
        old_minigame_return_town_player_to_standing();
        sequence->round_index++;
        if (sequence->round_index == SNOWBALL_ROUNDS) {
            sequence->timer_or_angle = SNOWBALL_END_DELAY;
            sequence->state = SNOWBALL_END;
            break;
        }
        old_snowball_create_targets(sequence);
        sequence->state = SNOWBALL_PICK_UP;
        break;

    case SNOWBALL_END:
        /* Let the score callbacks know when to remove their text. */
        if (tick_snowball_countdown(sequence)) {
            sequence->flags |= TOWN_COLLECTION_FINISHED;
            sequence->state++; /* SNOWBALL_REMOVE */
        }
        break;

    case SNOWBALL_REMOVE:
    {
        u16 *node_flags = &NODE_HEADER(sequence)->flags; /* BYTES: Setting the flag through NODE_HEADER compiles to other code. */

        *node_flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;
    }
    }

    /* Clamp the player to the starting area on the very tick that enters PICK_UP and thereafter. */
    if (sequence->state < SNOWBALL_PICK_UP) {
        return;
    }

    if (town_motion_state.x.v < WORLD_UNITS(SNOWBALL_MIN_X)) {
        town_motion_state.x.v = WORLD_UNITS(SNOWBALL_MIN_X);
    }
    if (town_motion_state.y.v < WORLD_UNITS(SNOWBALL_MIN_Y)) {
        town_motion_state.y.v = WORLD_UNITS(SNOWBALL_MIN_Y);
    }
    if (town_motion_state.x.v > WORLD_UNITS(SNOWBALL_MAX_X)) {
        town_motion_state.x.v = WORLD_UNITS(SNOWBALL_MAX_X);
    }
    if (town_motion_state.y.v > WORLD_UNITS(SNOWBALL_MAX_Y)) {
        town_motion_state.y.v = WORLD_UNITS(SNOWBALL_MAX_Y);
    }
}
