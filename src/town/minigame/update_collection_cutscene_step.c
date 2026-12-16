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

extern void return_zero_variadic(void *, s32);

/* The stage at +0x36 selects camera setup, animation and final camera clamping. */
void update_collection_cutscene_step(TownCollectionSequence *scene)
{
    TownTextSpriteInit draw;
    CollectionLineVector pos[2];
    s32 color[2];
    TownPlayerRecord *global = &scene_object_payload_alias;
    ObjectPosition *work;
    s16 *scores;
    ObjectNodeHeader *root = scene->owner;
    ObjectPosition *compare = root->position;
    TownCollectionActor *part = NODE_BODY(root);
    s16 mode = scene->state;
    u16 value;
    u16 flags;
    s32 i;
    s32 lim;
    s32 m1;
    ObjectPosition *motion_2;

    switch (mode) {
    case 0:
    {
        ObjectPosition *motion;
        u16 t6;
        s32 t10;

        SD_Call(0xB1);
        motion = ((&view_reference_entity));
        scene->saved_x = (motion->x).w.i;
        t6 = motion->y.w.i;
        scene->timer_or_angle = 4;
        scene->state = 1;
        scene->saved_y = t6;
        motion->velocity_z.v = 0xFFE00000;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        scene_object_payload_alias.action_callback = invoke_object_state_callback;
        global->sub_callback = D_80022C2C;
        t10 = global->facing;
        global->facing = (t10 + 0x1000) & 0xFE00;
    }
                        /* fall through */

    case 1:
    {
        s32 n2;
        s32 d2;
        ObjectPosition *motion;

        global->facing = (((u16)global->facing) + 0x200) & 0xFFF;
        value = scene->timer_or_angle - 1;
        scene->timer_or_angle = value;
        if ((s16)value > 0) {
            break;
        }
        scene->timer_or_angle = 0x10;
        scene->state = 2;
        motion = &view_reference_entity;
        motion->velocity_x.v =
            ((0x420 - scene->saved_x) << 16) /
            scene->timer_or_angle;
        n2 = (0x460 - scene->saved_y) << 16;
        d2 = scene->timer_or_angle;

        motion->velocity_z.v = 0xFFF40000;
        motion->velocity_y.v = n2 / d2;
        break;
    }

    case 2:
    {
        ObjectPosition *motion = ((&view_reference_entity));
        s32 h2;
        s32 rmw;

        rmw = ((u16)global->facing);
        h2 = motion->x.w.i;
        rmw += 0x200;
        global->facing = rmw & 0xFFF;
        if (h2 < 0x420) {
            motion->x.w.i = 0x420;
        }
        value = scene->timer_or_angle - 1;
        scene->timer_or_angle = value;
        if ((s16)value > 0) {
            break;
        }
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        scene->state = 3;
        break;
    }

    case 3:
        lim = 0x044FFFFF;

        work = &view_reference_entity;
        motion_2 = work;
        if (motion_2->y.v <= lim) {
            motion_2->y.v += (0x04500000 - motion_2->y.v) >> 1;
        }
        m1 = motion_2->y.v;
        if (m1 > 0x04700000) {
            motion_2->y.v = m1 + ((0x04700000 - m1) >> 1);
        }
        global->facing = (((u16)global->facing) + 0x200) & 0xFFF;
        i = query_lowered_transform_position(work);
        if (motion_2->z.w.i < i) {
            break;
        }
        if (global->facing != 0x800) {
            break;
        }
        tw_sd_sq_ld_call(0x24, 0x200);
        scene->state = 4;
        create_eight_linked_scene_sprites(scene);
        initialize_scene_action_record(global, work, &reference_tile_object);
        break;

    case 4:
        if (part->state == 7) {
            scene->state = 5;
        }
        break;

    case 5:
    {
        ObjectPosition *motion;

        if (global->facing >= 0xA00) {
            global->facing = ((u16)global->facing) - 0x200;
        } else if (global->facing < 0x601) {
            global->facing = ((u16)global->facing) + 0x200;
        }
        return_zero_variadic(collection_cutscene_angle_format, global->facing);
        if (service_script_controller() != 0) {
            break;
        }
        if (part->state != 8) {
            break;
        }
        global->facing = 0x800;
        stop_scene_player_and_defer_action_setup();
        apply_global_scene_value(movement_action_handler_table);
        motion = ((&view_reference_entity));
        scene->saved_x = (motion->x).w.i;
        scene->saved_y = motion->y.w.i;
        scene->angle = 0;
        scene->flags &= 0x7FFF;
        scene->state = 6;
        break;
    }

    case 6:
    {
        s32 t;
        s32 magnitude;
        u16 old_flags;
        u16 selected_flags;

        if ((s16) scene->flags & 0x8000) {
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
            if ((s16)scene->flags & 0x8000) {
                selected_flags = old_flags & 0x7FFF;
            } else {
                selected_flags = old_flags | 0x8000;
            }
            scene->flags = selected_flags;
        }
        pos[1].z = 0;
        pos[0].z = 0;
        pos[0].x = scene->saved_x;
        pos[0].y = scene->saved_y;
        pos[1].x = scene->saved_x +
                  rsin(scene->angle) / 24;
        t = rcos(scene->angle);

        color[1] = 0x202020;
        color[0] = 0x202020;
        pos[1].y = scene->saved_y - t / 24;
        if (part->state == 9) {
            stop_scene_player_and_defer_action_setup();
            apply_global_scene_value(movement_action_handler_table);
            create_paired_vector_color_effect(D_80022454, pos, color, scene);
            scene->timer_or_angle = 0x200;
            scene->angle_step = 0;
            scene->state = 7;
            scene->flags &= 0x7FFF;
        } else {
            create_paired_vector_color_effect(D_8002241C, pos, color, scene);
        }
        break;
    }

    case 7:
    {
        s32 magnitude;
        u16 old_flags;
        u16 selected_flags;

        if ((s16) scene->flags & 0x8000) {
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
            if ((s16)scene->flags & 0x8000) {
                selected_flags = old_flags & 0x7FFF;
            } else {
                selected_flags = old_flags | 0x8000;
            }
            scene->flags = selected_flags;
        }
        scene->timer_or_angle =
            (scene->timer_or_angle + scene->angle_step + 0x1000) & 0xFFF;
        create_rotating_layered_line_cage(scene);
        if (part->state != 0xA) {
            break;
        }
        initialize_town_context_action();
        global->action_callback = update_actor_interaction_actions;
        draw.x = scene->round_index * 0x10 + 0x64;
        draw.y = 0xB6;
        draw.blend_mode = 3;
        draw.color = 0x808080;
        draw.clut = 0x7C80;
        /* NOTE: draw is not initialised here, so this clears bit 0 of whatever stale stack word retail leaves in
         * flags; the other bits keep that stale value too. */
        draw.flags &= 0xFFFE;
        draw.text = &snowball_round_score_text[scene->round_index];
        draw.value_source = &snowball_round_scores[scene->round_index];
        draw.state = 0;
        draw.delay = 0;
        draw.owner = scene;
        create_text_sprite_object(tick_scene_value_text, &draw);
        scene->state = 8;
        break;
    }

    case 8:
        i = 7;
        scores = snowball_round_scores;
        do {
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
        } while (i >= 0);
        if (part->state == 0xB) {
            scene->timer_or_angle = 0x1E;
            scene->state = 9;
        }
        break;

    case 9:
        value = scene->timer_or_angle - 1;
        scene->timer_or_angle = value;
        if ((s16)value <= 0) {
            scene->state = 0xA;
        }
        break;

    case 10:
        flags = scene->flags;
        if ((flags & 2) == 0) {
            break;
        }
        scene->flags = flags & 0xFFFD;
        initialize_town_context_action();
        value = scene->round_index + 1;
        scene->round_index = value;
        if ((s16)value == 8) {
            SD_Call(0xB1);
            scene->timer_or_angle = 0x78;
            scene->state = 0xFF;
        } else {
            create_eight_linked_scene_sprites(scene);
            scene->state = 4;
        }
        break;

    case 0xFF:
        value = scene->timer_or_angle - 1;
        scene->timer_or_angle = value;
        if ((s16)value <= 0) {
            tw_sd_sq_ld_call(0x20, 0x200);
            scene->flags |= TOWN_COLLECTION_FINISHED;
            scene->state++;
        }
        break;

    case 0x100:
        clear_resident_bit(0xA5);
        NODE_HEADER(scene)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;

    }

    if (scene->state >= 4) {
        s32 *motion = (s32 *)((u8 *)(&view_reference_entity));

        if (motion[0] <= 0x03CFFFFF) {
            motion[0] = 0x03D00000;
        }
        if (motion[1] <= 0x044FFFFF) {
            motion[1] = 0x04500000;
        }
        if (motion[0] > 0x04700000) {
            motion[0] = 0x04700000;
        }
        if (motion[1] > 0x04700000) {
            motion[1] = 0x04700000;
        }
    }
}
