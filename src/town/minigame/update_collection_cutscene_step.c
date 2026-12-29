#include "script_symbols.h"
#include "common.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "town/minigame.h"
#include "town/minigame/snowball.h"
#include "shared/position_views.h"
#include "shared/entity.h"
#include "shared/town_handler_entries.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/town_pointees.h"
#include "town/person/position.h"
#include "engine/runtime.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "town/map.h"
#include "town/minigame/object.h"
#include "town/player.h"
#include "town/player/state.h"
#include "slus/utility_hooks.h"
#include "shared/direction.h"
#include "script_symbols.h"
#include "engine/text.h"

/* The current entry in snowball_round_scores determines the hit sound. */
enum SnowballHitThreshold {
    SNOWBALL_HIGH_HIT_THRESHOLD = 7, /* Switch to the second sound from the seventh hit of the round onward */
};

/* Runs the snowball game: brings the player into place, shows the aim, counts the targets hit in each of eight rounds
 * and ends the game. */
void update_snowball_minigame(TownCollectionSequence *scene)
{
    TextGlyphBody score_label;
    SVECTOR aim_endpoints[2];
    SpriteColor color[2];
    TownPlayerRecord *player = &town_player_record;
    ObjectPosition *player_position;
    ObjectNodeHeader *actor_node = scene->actor_node;
    ObjectPosition *actor_position = actor_node->position;
    TownCollectionActor *actor = NODE_BODY(actor_node);
    s16 mode = scene->state;
    u16 flags;
    s32 height_or_index;
    s32 current_y;

    switch (mode) {
    case SNOWBALL_BEGIN:
    {
        ObjectPosition *motion;
        u16 saved_y;
        s32 facing;

        SD_Call(AUDIO_FADE_SEQUENCE_FAST);
        motion = &view_reference_entity;
        scene->saved_x = motion->x.w.i;
        saved_y = motion->y.w.i;
        scene->timer_or_angle = 4;
        scene->state = SNOWBALL_TWIRL;
        scene->saved_y = saved_y;
        motion->velocity_z.v = WORLD_UNITS(-32);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        town_player_record.action_callback = invoke_object_state_callback;
        player->sub_callback = apply_gravity_and_clamp_to_surface;
        facing = player->facing;
        player->facing = (facing + ANGLE_FULL_TURN) & FACING_STEP_MASK;
    }
                        /* fall through */

    case SNOWBALL_TWIRL:
    {
        s32 velocity_y;
        ObjectPosition *motion;

        player->facing = (player->facing + ANGLE_STEP) & ANGLE_MASK;
        scene->timer_or_angle--;
        if (scene->timer_or_angle > 0) {
            break;
        }
        scene->timer_or_angle = 0x10;
        scene->state = SNOWBALL_TWIRL_ACROSS;
        motion = &view_reference_entity;
        motion->velocity_x.v =
            ((0x420 - scene->saved_x) << 16) /
            scene->timer_or_angle;
        velocity_y = ((0x460 - scene->saved_y) << 16) / scene->timer_or_angle;
        motion->velocity_z.v = WORLD_UNITS(-12);
        motion->velocity_y.v = velocity_y;
        break;
    }

    case SNOWBALL_TWIRL_ACROSS:
    {
        ObjectPosition *motion = &view_reference_entity;
        s32 player_x;
        s32 next_facing;

        next_facing = (u16)player->facing;
        player_x = motion->x.w.i;
        next_facing += ANGLE_STEP;
        player->facing = next_facing & ANGLE_MASK;
        if (player_x < 0x420) {
            motion->x.w.i = 0x420;
        }
        scene->timer_or_angle--;
        if (scene->timer_or_angle > 0) {
            break;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        scene->state = SNOWBALL_TWIRL_LAND;
        break;
    }

    case SNOWBALL_TWIRL_LAND:
        player_position = &view_reference_entity;
        if (player_position->y.v < WORLD_UNITS(0x450)) {
            player_position->y.v += (WORLD_UNITS(0x450) - player_position->y.v) >> 1;
        }
        current_y = player_position->y.v;
        if (current_y > WORLD_UNITS(0x470)) {
            player_position->y.v = current_y + ((WORLD_UNITS(0x470) - current_y) >> 1);
        }
        player->facing = (player->facing + ANGLE_STEP) & ANGLE_MASK;
        height_or_index = query_ground_height(player_position);
        if (player_position->z.w.i < height_or_index) {
            break;
        }
        if (player->facing != ANGLE_HALF_TURN) {
            break;
        }
        tw_sd_sq_ld_call(TOWN_SEQUENCE_MINIGAME, AUDIO_PLAY_SEQUENCE);
        scene->state = SNOWBALL_PICK_UP;
        create_snowball_targets(scene);
        start_player_standing(player, player_position, &reference_tile_object);
        break;

    case SNOWBALL_PICK_UP:
        if (actor->state == SNOWBALL_ACTOR_CARRY_STAND) {
            scene->state = SNOWBALL_STAND;
        }
        break;

    case SNOWBALL_STAND:
    {
        ObjectPosition *motion;

        if (player->facing >= 0xA00) {
            player->facing -= ANGLE_STEP;
        } else if (player->facing < 0x601) {
            player->facing += ANGLE_STEP;
        }
        return_zero_variadic(collection_cutscene_angle_format, player->facing);
        if (is_runtime_script_or_map_change_pending() != 0) {
            break;
        }
        if (actor->state != SNOWBALL_ACTOR_CARRY_AIM) {
            break;
        }
        player->facing = ANGLE_HALF_TURN;
        stop_scene_player_and_defer_action_setup();
        set_player_direction_frames(movement_interaction_direction_frames);
        motion = &view_reference_entity;
        scene->saved_x = motion->x.w.i;
        scene->saved_y = motion->y.w.i;
        scene->angle = 0;
        scene->flags &= ~TOWN_COLLECTION_SWING_BACK;
        scene->state = SNOWBALL_AIM;
        break;
    }

    case SNOWBALL_AIM:
    {
        s32 cosine;
        s32 magnitude;
        u16 old_flags;
        u16 selected_flags;

        if ((s16) scene->flags & TOWN_COLLECTION_SWING_BACK) {
            scene->angle -= 0x20;
        } else {
            scene->angle += 0x20;
        }
        magnitude = scene->angle;
        if (magnitude < 0) {
            magnitude = -magnitude;
        }
        if (magnitude >= ANGLE_STEP) {
            old_flags = scene->flags;
            if ((s16)scene->flags & TOWN_COLLECTION_SWING_BACK) {
                selected_flags = old_flags & ~TOWN_COLLECTION_SWING_BACK;
            } else {
                selected_flags = old_flags | TOWN_COLLECTION_SWING_BACK;
            }
            scene->flags = selected_flags;
        }
        aim_endpoints[0].vz = aim_endpoints[1].vz = 0;
        aim_endpoints[0].vx = scene->saved_x;
        aim_endpoints[0].vy = scene->saved_y;
        aim_endpoints[1].vx = scene->saved_x +
                  rsin(scene->angle) / 24;
        cosine = rcos(scene->angle);

        color[0].word = color[1].word = SNOWBALL_AIM_LINE_GRAY;
        aim_endpoints[1].vy = scene->saved_y - cosine / 24;
        if (actor->state == SNOWBALL_ACTOR_CARRY_CURVE) {
            stop_scene_player_and_defer_action_setup();
            set_player_direction_frames(movement_interaction_direction_frames);
            create_translucent_gradient_line(retire_line_effect_on_linked_phase, aim_endpoints, color, scene);
            scene->timer_or_angle = ANGLE_STEP;
            scene->angle_step = 0;
            scene->state = SNOWBALL_CURVE;
            scene->flags &= ~TOWN_COLLECTION_SWING_BACK;
        } else {
            create_translucent_gradient_line(retire_transient_line_effect, aim_endpoints, color, scene);
        }
        break;
    }

    case SNOWBALL_CURVE:
    {
        s32 magnitude;
        u16 old_flags;
        u16 selected_flags;

        if ((s16) scene->flags & TOWN_COLLECTION_SWING_BACK) {
            scene->angle_step -= 4;
        } else {
            scene->angle_step += 4;
        }
        magnitude = scene->angle_step;
        if (magnitude < 0) {
            magnitude = -magnitude;
        }
        if (magnitude >= 0x100) {
            old_flags = scene->flags;
            if ((s16)scene->flags & TOWN_COLLECTION_SWING_BACK) {
                selected_flags = old_flags & ~TOWN_COLLECTION_SWING_BACK;
            } else {
                selected_flags = old_flags | TOWN_COLLECTION_SWING_BACK;
            }
            scene->flags = selected_flags;
        }
        scene->timer_or_angle =
            (scene->timer_or_angle + scene->angle_step + ANGLE_FULL_TURN) & ANGLE_MASK;
        create_rotating_layered_line_cage(scene);
        if (actor->state != SNOWBALL_ACTOR_ROLL) {
            break;
        }
        return_town_player_to_standing();
        player->action_callback = update_actor_interaction_actions;
        score_label.x = scene->round_index * 0x10 + 0x64;
        score_label.y = 0xB6;
        score_label.blend_mode = BLEND_RATE_ADD_QUARTER;
        score_label.color = COLOR_NEUTRAL;
        score_label.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
        /* NOTE: score_label is not initialised here, so this clears bit 0 of whatever stale stack word retail leaves in
         * flags; the other bits keep that stale value too. */
        score_label.flags &= ~TEXT_SEMI_TRANS;
        score_label.text = snowball_round_score_text[scene->round_index];
        score_label.number = &snowball_round_scores[scene->round_index];
        score_label.state = 0;
        score_label.timer = 0;
        score_label.owner = scene;
        create_text_sprite_object(tick_scene_value_text, &score_label);
        scene->state = SNOWBALL_ROLL;
        break;
    }

    case SNOWBALL_ROLL:
        for (height_or_index = SNOWBALL_LAST_TARGET; height_or_index >= 0; height_or_index--) {
            ObjectNodeHeader *node = scene->targets[height_or_index];
            SnowballTargetBody *target = NODE_BODY(node);
            u16 target_flags = target->flags;
            ObjectPosition *node_pos = node->position;

            if ((target_flags & SNOWBALL_TARGET_NO_SCORE_MASK) == 0) {
                s32 distance_x;
                s32 distance_y;

                distance_x = abs(node_pos->x.w.i - actor_position->x.w.i);
                distance_y = abs(node_pos->y.w.i - actor_position->y.w.i);
                if (distance_x + distance_y < 0x20) {
                    target->flags = target_flags | SNOWBALL_TARGET_STRUCK;
                    snowball_round_scores[scene->round_index]++;
                    if (snowball_round_scores[scene->round_index] < SNOWBALL_HIGH_HIT_THRESHOLD) {
                        SD_Call(AUDIO_SNOWBALL_HIT);
                    } else {
                        SD_Call(AUDIO_SNOWBALL_HIGH_HIT);
                    }
                }
            }
        }
        if (actor->state == SNOWBALL_ACTOR_RETURN) {
            scene->timer_or_angle = 0x1E;
            scene->state = SNOWBALL_ROLLED;
        }
        break;

    case SNOWBALL_ROLLED:
        scene->timer_or_angle--;
        if (scene->timer_or_angle <= 0) {
            scene->state = SNOWBALL_NEXT_ROUND;
        }
        break;

    case SNOWBALL_NEXT_ROUND:
        flags = scene->flags;
        if ((flags & TOWN_COLLECTION_THROW_DONE) == 0) {
            break;
        }
        scene->flags = flags & ~TOWN_COLLECTION_THROW_DONE;
        return_town_player_to_standing();
        scene->round_index++;
        if (scene->round_index == SNOWBALL_ROUND_COUNT) {
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            scene->timer_or_angle = 0x78;
            scene->state = SNOWBALL_END;
        } else {
            create_snowball_targets(scene);
            scene->state = SNOWBALL_PICK_UP;
        }
        break;

    case SNOWBALL_END:
        scene->timer_or_angle--;
        if (scene->timer_or_angle <= 0) {
            tw_sd_sq_ld_call(TOWN_SEQUENCE_AFTER_GAME, AUDIO_PLAY_SEQUENCE);
            scene->flags |= TOWN_COLLECTION_FINISHED;
            scene->state++;
        }
        break;

    case SNOWBALL_REMOVE:
        clear_resident_bit(F_minigame_tyu);
        NODE_MARK_REMOVE(scene);
        break;

    }

    if (scene->state >= SNOWBALL_PICK_UP) {
        ObjectPosition *motion = &view_reference_entity;

        if (motion->x.v < WORLD_UNITS(0x3D0)) {
            motion->x.v = WORLD_UNITS(0x3D0);
        }
        if (motion->y.v < WORLD_UNITS(0x450)) {
            motion->y.v = WORLD_UNITS(0x450);
        }
        if (motion->x.v > WORLD_UNITS(0x470)) {
            motion->x.v = WORLD_UNITS(0x470);
        }
        if (motion->y.v > WORLD_UNITS(0x470)) {
            motion->y.v = WORLD_UNITS(0x470);
        }
    }
}
