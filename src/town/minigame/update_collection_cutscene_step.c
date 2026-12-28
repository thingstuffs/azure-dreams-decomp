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


/* Runs the snowball game: brings the player into place, shows the aim, counts the targets hit in each of eight rounds
 * and ends the game. */
void update_snowball_minigame(TownCollectionSequence *scene)
{
    TextGlyphBody draw;
    SVECTOR pos[2];
    SpriteColor color[2];
    TownPlayerRecord *global = &town_player_record;
    ObjectPosition *work;
    s16 *scores;
    ObjectNodeHeader *root = scene->actor_node;
    ObjectPosition *compare = root->position;
    TownCollectionActor *part = NODE_BODY(root);
    s16 mode = scene->state;
    u16 flags;
    s32 i;
    s32 lim;
    s32 m1;

    switch (mode) {
    case SNOWBALL_BEGIN:
    {
        ObjectPosition *motion;
        u16 t6;
        s32 facing;

        SD_Call(AUDIO_FADE_SEQUENCE_FAST);
        motion = &view_reference_entity;
        scene->saved_x = motion->x.w.i;
        t6 = motion->y.w.i;
        scene->timer_or_angle = 4;
        scene->state = SNOWBALL_TWIRL;
        scene->saved_y = t6;
        motion->velocity_z.v = WORLD_UNITS(-32);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        town_player_record.action_callback = invoke_object_state_callback;
        global->sub_callback = apply_gravity_and_clamp_to_surface;
        facing = global->facing;
        global->facing = (facing + ANGLE_FULL_TURN) & 0xFE00;
    }
                        /* fall through */

    case SNOWBALL_TWIRL:
    {
        s32 n2;
        s32 d2;
        ObjectPosition *motion;

        global->facing = (global->facing + ANGLE_STEP) & ANGLE_MASK;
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
        n2 = (0x460 - scene->saved_y) << 16;
        d2 = scene->timer_or_angle;

        motion->velocity_z.v = WORLD_UNITS(-12);
        motion->velocity_y.v = n2 / d2;
        break;
    }

    case SNOWBALL_TWIRL_ACROSS:
    {
        ObjectPosition *motion = &view_reference_entity;
        s32 h2;
        s32 rmw;

        rmw = (u16)global->facing;
        h2 = motion->x.w.i;
        rmw += ANGLE_STEP;
        global->facing = rmw & ANGLE_MASK;
        if (h2 < 0x420) {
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
        lim = 0x044FFFFF;

        work = &view_reference_entity;
        if (work->y.v <= lim) {
            work->y.v += (0x04500000 - work->y.v) >> 1;
        }
        m1 = work->y.v;
        if (m1 > 0x04700000) {
            work->y.v = m1 + ((0x04700000 - m1) >> 1);
        }
        global->facing = (global->facing + ANGLE_STEP) & ANGLE_MASK;
        i = query_ground_height(work);
        if (work->z.w.i < i) {
            break;
        }
        if (global->facing != ANGLE_HALF_TURN) {
            break;
        }
        tw_sd_sq_ld_call(0x24, 0x200);
        scene->state = SNOWBALL_PICK_UP;
        create_snowball_targets(scene);
        start_player_standing(global, work, &reference_tile_object);
        break;

    case SNOWBALL_PICK_UP:
        if (part->state == SNOWBALL_ACTOR_CARRY_STAND) {
            scene->state = SNOWBALL_STAND;
        }
        break;

    case SNOWBALL_STAND:
    {
        ObjectPosition *motion;

        if (global->facing >= 0xA00) {
            global->facing -= ANGLE_STEP;
        } else if (global->facing < 0x601) {
            global->facing += ANGLE_STEP;
        }
        return_zero_variadic(collection_cutscene_angle_format, global->facing);
        if (is_runtime_script_or_map_change_pending() != 0) {
            break;
        }
        if (part->state != SNOWBALL_ACTOR_CARRY_AIM) {
            break;
        }
        global->facing = ANGLE_HALF_TURN;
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
        s32 t;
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
        if (magnitude >= 0x200) {
            old_flags = scene->flags;
            if ((s16)scene->flags & TOWN_COLLECTION_SWING_BACK) {
                selected_flags = old_flags & ~TOWN_COLLECTION_SWING_BACK;
            } else {
                selected_flags = old_flags | TOWN_COLLECTION_SWING_BACK;
            }
            scene->flags = selected_flags;
        }
        pos[0].vz = pos[1].vz = 0;
        pos[0].vx = scene->saved_x;
        pos[0].vy = scene->saved_y;
        pos[1].vx = scene->saved_x +
                  rsin(scene->angle) / 24;
        t = rcos(scene->angle);

        color[0].word = color[1].word = 0x202020;
        pos[1].vy = scene->saved_y - t / 24;
        if (part->state == SNOWBALL_ACTOR_CARRY_CURVE) {
            stop_scene_player_and_defer_action_setup();
            set_player_direction_frames(movement_interaction_direction_frames);
            create_translucent_gradient_line(retire_line_effect_on_linked_phase, pos, color, scene);
            scene->timer_or_angle = 0x200;
            scene->angle_step = 0;
            scene->state = SNOWBALL_CURVE;
            scene->flags &= ~TOWN_COLLECTION_SWING_BACK;
        } else {
            create_translucent_gradient_line(retire_transient_line_effect, pos, color, scene);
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
        if (part->state != SNOWBALL_ACTOR_ROLL) {
            break;
        }
        return_town_player_to_standing();
        global->action_callback = update_actor_interaction_actions;
        draw.x = scene->round_index * 0x10 + 0x64;
        draw.y = 0xB6;
        draw.blend_mode = BLEND_RATE_ADD_QUARTER;
        draw.color = COLOR_NEUTRAL;
        draw.clut = CLUT_ID(0, 498);
        /* NOTE: draw is not initialised here, so this clears bit 0 of whatever stale stack word retail leaves in
         * flags; the other bits keep that stale value too. */
        draw.flags &= ~TEXT_SEMI_TRANS;
        draw.text = snowball_round_score_text[scene->round_index];
        draw.number = &snowball_round_scores[scene->round_index];
        draw.state = 0;
        draw.timer = 0;
        draw.owner = scene;
        create_text_sprite_object(tick_scene_value_text, &draw);
        scene->state = SNOWBALL_ROLL;
        break;
    }

    case SNOWBALL_ROLL:
        i = 7;
        scores = snowball_round_scores;
        while (i >= 0) {
            ObjectNodeHeader *node = scene->targets[i];
            SnowballTargetBody *target = NODE_BODY(node);
            u16 node_flags = target->flags;
            ObjectPosition *node_pos = node->position;

            if ((node_flags & 3) == 0) {
                s32 delta0;
                s32 delta1;

                delta0 = abs(node_pos->x.w.i - compare->x.w.i);
                delta1 = abs(node_pos->y.w.i - compare->y.w.i);
                if (delta0 + delta1 < 0x20) {
                    target->flags = node_flags | 1;
                    scores[scene->round_index]++;
                    if (scores[scene->round_index] < 7) {
                        SD_Call(0x702);
                    } else {
                        SD_Call(0x703);
                    }
                }
            }
            i--;
        }
        if (part->state == SNOWBALL_ACTOR_RETURN) {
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
        if (scene->round_index == 8) {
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
            tw_sd_sq_ld_call(0x20, 0x200);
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

        if (motion->x.v <= 0x03CFFFFF) {
            motion->x.v = WORLD_UNITS(0x3D0);
        }
        if (motion->y.v <= 0x044FFFFF) {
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
