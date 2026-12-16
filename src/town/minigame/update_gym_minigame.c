#include "common.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "town/minigame.h"
#include "engine/menu.h"
#include "town/minigame/gym.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_handler_entries.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/player.h"
#include "town/minigame/position.h"
#include "town/minigame/object.h"
#include "town/data.h"





extern s32 text_sprite_builder_address[4];

/* Update the gym targets, score displays and finish sequence. */
void update_gym_minigame(GymState *state_obj) {
    SceneTileObject *tile = NULL;
    s32 count;
    TownPlayerRecord *main_state = &scene_object_payload_alias;
    s32 state;
    u16 timer;
    s32 two;
    ObjectNodeHeader *obj;
    GymSpriteObject *sprite;
    GymScoreObject *score;
    ObjectPosition *position;
    SpriteFrameState *image;

    state = state_obj->state;
    timer = state_obj->timer - 1;
    state_obj->timer = timer;
    switch (state) {
    case 0:
        if (test_resident_bit(0x524) != 0) {
            ObjectPosition *motion;
            s32 angle;

            angle = main_state->facing;
            angle = (angle + 0x1000) & 0xFE00;
            main_state->facing = angle;
            SD_Call(0xB1);
            clear_resident_bit(0x524);
            state_obj->timer = 4;
            state_obj->flags = 0;
            (*(u16 *)((u8 *)state_obj + 0))++;
            motion = (&view_reference_entity);
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            motion->velocity_z.v = 0xFFE00000;
            main_state->action_callback = invoke_object_state_callback;
            main_state->sub_callback = gym_object_state_address;
            state_obj->score = 0;
        }
        break;

    case 1:
        main_state->facing =
            (main_state->facing + 0x200) & 0xFFF;
        if (state_obj->timer <= 0) {
            ObjectPosition *motion = (&view_reference_entity);
            s32 value;

            state_obj->timer = 8;
            motion->velocity_x.v =
                (0x03800000 - motion->x.v) / state_obj->timer;
            value = (0x03800000 - motion->y.v) /
                state_obj->timer;
            motion->velocity_z.v = 0xFFF40000;
            motion->velocity_y.v = value;
            state_obj->state++;
        }
        break;

    case 2:
    {
        s32 raw;
        s32 masked_angle;

        raw = (u16)main_state->facing + 0x200;
        masked_angle = raw & 0xFFF;
        main_state->facing = masked_angle;
        if (state_obj->timer <= 0) {
            ObjectPosition *motion = (&view_reference_entity);

            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if (masked_angle == 0) {
                state_obj->state++;
            }
        }
    }
        break;

    case 3:
    {
        ObjectPosition *motion = (&view_reference_entity);
        void (*loop_asset)(GymSpriteObject *);
        char **table_base;
        char **table_cursor;
        s8 one;
        s16 flag_one;
        ObjectNodeHeader **list_head;
        s32 display_y;

        main_state->facing =
            (main_state->facing + 0x200) & 0xFFF;
        if (motion->z.w.i >= query_lowered_transform_position(motion)) {
            s32 cur_angle = main_state->facing;

            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            if ((cur_angle == 0) && (service_script_controller() == 0)) {
                SD_Call(0x200);
                one = 1;
                list_head = &NODE_HEADER(main_state)->next;
                flag_one = gym_lane;
                main_state->sub_callback = gym_object_state_address;
                flag_one = 1;
                gym_lane = flag_one;
                motion->y.v = 0x03800000;
                {
                    s32 *velocity_y = &motion->velocity_y.v;

                    *velocity_y = 0;
                }
                gym_lane_delay = 0;
                view_reference_entity.x.v = gym_view_reference_x << 16;

                obj = allocate_list_node(one, list_head);
                if (obj != NULL) {
                    obj->update_callback = gym_object_callback;
                    register_node(obj, build_menu_line_tile_packets);
                    tile = NODE_BODY(obj);
                    tile->panel.x = 0xC8;
                    tile->panel.y = 0xA0;
                    tile->panel.width = 0x60;
                    tile->panel.height = 0x1C;
                    tile->panel.blend_mode = 2;
                    tile->panel.flags = 1;
                    tile->panel.color = 0x404040;
                    tile->linked = state_obj;
                }

                count = 1;
                loop_asset = update_linked_four_column_number;
                table_base = gym_score_text_buffer_pointers;
                table_cursor = table_base + 1;
                display_y = 0xB0;
loop_0:
                obj = allocate_list_node(1, &scene_object_list_anchor.next);
                if (obj != NULL) {

                    sprite = NODE_BODY(obj);

                    obj->update_callback = loop_asset;
                    register_node(obj, text_sprite_builder_address);
                    sprite->x = 0xCC;
                    sprite->blend_mode = 3;
                    sprite->y = display_y;
                    sprite->clut = 0x7C80;
                    sprite->color = 0x808080;
                    sprite->controller = state_obj;
                    sprite->value = count ? &state_obj->score : &GAME_STATE->gym_high_score;
                    sprite->text = *table_cursor;
                }
                table_cursor--;
                count--;
                display_y -= 0xC;
                if (count >= 0)
                    goto loop_0;

                obj = allocate_flagged_object_node(0x136);
                if (obj != NULL) {

                    score = NODE_BODY(obj);

                    obj->update_callback = gym_score_update_address;
                    register_node(obj, project_sprite_chain);
                    image = obj->sprite;
                    image->scale_y = 0x1000;
                    image->scale_x = 0x1000;
                    image->source = &gym_sprite_source;
                    image->frame_index = 0;
                    image->frame_ticks = 0;
                    image->color.word = 0x808080;
                    position = obj->position;
                    position->x.v = 0x03800000;
                    position->y.v = 0x03C00000;
                    position->z.v = 0;
                    score->controller = state_obj;
                    score->state = 0x20;
                    score->timer = 4;
                }
                apply_global_scene_value(counted_action_handler_table);
                state_obj->state++;
            }
        }
    }
        break;

    case 4:
        if (reference_tile_object.flags & 0x6000) {
            apply_global_scene_value(movement_action_handler_table);
            state_obj->state++;
        }
        break;

    case 5:
    {
        u16 angle;

        angle = (main_state->facing + 0xE00) & 0xFFF;
        main_state->facing = angle;
        if (angle == 0xC00) {
            apply_global_scene_value(countdown_action_handler_table);
            state_obj->state++;
        }
    }
        break;

    case 6:
        if (reference_tile_object.flags & 0x6000) {
            state_obj->timer = 1;
            apply_global_scene_value(counted_action_handler_table);
            main_state->sub_callback = update_gym_lane_selection;
            state_obj->state = 0x20;
        }
        break;

    case 0x20:
    {
        count = state - (GAME_STATE->gym_high_score / 10);
        if (count <= 0) {
            count = 1;
        }
        if (((s16)timer % count) == 0) {
            obj = allocate_flagged_object_node(0x136);

            if (obj != NULL) {
                s32 random;

                score = NODE_BODY(obj);
                obj->update_callback = gym_score_update_address;
                register_node(obj, project_sprite_chain);
                image = obj->sprite;
                image->scale_y = 0x1000;
                image->scale_x = 0x1000;
                image->source = &gym_sprite_source;
                image->frame_index = 0;
                image->frame_ticks = 0;
                image->color.word = 0x808080;
                random = rand();
                score->target = random % 3;
                score->timer = (rand() & 0x1F) + 0x20;
                position = obj->position;
                position->x.v = 0x02A00000;
                position->y.v = 0x03800000;
                position->z.v = 0xFFC00000;
                position->velocity_x.v =
                    (((gym_lane_positions[score->target] +
                       score->target * 8) << 16) - position->x.v) /
                    score->timer;
                position->velocity_z.v = 0xFFF40000;
                position->velocity_y.v = 0x180000 / score->timer;
                score->controller = state_obj;
            }
        }
        if (state_obj->flags & 1) {
            main_state->sub_callback = gym_object_state_address;
            apply_global_scene_value(countdown_action_handler_table);
            gym_lane_delay = 0;
            gym_lane = 1;
            view_reference_entity.velocity_x.v = 0;
            state_obj->timer = 0x40;
            state_obj->state++;
        }
    }
        break;

    case 0x21:
    {
        s32 current;

        two = 0x03800000;
        current = view_reference_entity.x.v;
        view_reference_entity.x.v =
            current + ((two - current) >> 1);
        if (state_obj->timer <= 0) {
            obj = allocate_flagged_object_node(0x136);

            if (obj != NULL) {

                score = NODE_BODY(obj);
                obj->update_callback = gym_score_update_address;
                register_node(obj, project_sprite_chain);
                image = obj->sprite;
                image->scale_y = 0x1000;
                image->scale_x = 0x1000;
                image->source = &gym_sprite_source;
                image->frame_index = 0;
                image->frame_ticks = 0;
                image->color.word = 0x808080;
                score->target = 1;
                score->timer = 0x20;
                position = obj->position;
                position->x.v = 0x02A00000;
                position->y.v = two;
                position->z.v = 0xFFC00000;
                position->velocity_x.v =
                    (((gym_lane_positions[score->target] +
                       score->target * 8) << 16) - position->x.v) /
                    score->timer;
                position->velocity_z.v = 0xFFF40000;
                position->velocity_y.v = 0x180000 / score->timer;
                score->controller = state_obj;
                score->state = 0x40;
            }

            obj = allocate_list_node(1, &NODE_HEADER(main_state)->next);
            if (obj != NULL) {
                obj->update_callback = gym_object_callback;
                register_node(obj, build_menu_line_tile_packets);
                tile = NODE_BODY(obj);
                tile->panel.x = 0x78;
                tile->panel.y = 0x72;
                tile->panel.width = 0x50;
                tile->panel.height = 0x10;
                tile->panel.blend_mode = 2;
                tile->panel.flags = 1;
                tile->panel.color = 0x404040;
                tile->linked = state_obj;
            }

            obj = allocate_list_node(1, &NODE_HEADER(main_state)->next);
            if (obj != NULL) {
                s32 first;
                s32 second;
                s32 color;
                char *base;

                sprite = NODE_BODY(obj);

                obj->update_callback = D_80024070;
                register_node(obj, text_sprite_builder_address);
                /* BUG: The allocation above is not checked. With the node pool exhausted, retail reads through the null tile pointer
                 * here; the low 64 KB is mapped on the console, so the load does not fault. */
                first = tile->panel.x + 4;
                sprite->x = first;
                second = (u16)tile->panel.y + 4;
                sprite->blend_mode = 3;
                base = gym_finish_banner_text_pointer;
                sprite->clut = 0x7C80;
                color = 0x808080;
                sprite->color = color;
                sprite->controller = state_obj;
                sprite->text = base;
                sprite->y = second;
            }
            state_obj->state++;
        }
    }
        break;

    case 0x22:
        if (main_state->facing != 0) {
            main_state->facing =
                (main_state->facing + 0x200) & 0xFFF;
        }
        if (state_obj->flags & 2) {
            state_obj->timer = 6;
            state_obj->state++;
        }
        break;

    case 0x23:
        if ((s16)timer <= 0) {
            SD_Call(0xB1);
            state_obj->timer = 0x3C;
            state_obj->state = 0xFF;
        }
        break;

    case 0xFF:
        if ((s16)timer <= 0) {
            SD_Call(0x200);
            initialize_scene_action_record(main_state, (&view_reference_entity), ((&reference_tile_object)));
            state_obj->state = 0;
        }
        break;

    default:
        break;
    }
}
