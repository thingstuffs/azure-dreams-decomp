#include "common.h"
#include "shared/town_object.h"
#include "town/scene/collection.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/game_state.h"
#include "town/scene/object/menu_visual_data.h"
#include "shared/object_node_flags.h"


/* Updates timed object spawning, result displays, and the stored best value. */
void run_menu_entry_animation(FallingSceneController *self) {
    char *result_data;
    s16 level_period;
    s16 spawn_period;
    s32 *target_y;
    ObjectNodeHeader *obj;
    SpriteFrameState *part;
    TownObjectRecord *actor;
    FallingSceneLabel *label;
    FallingScenePanel *panel;

    level_period = 42 - self->level / 6;
    spawn_period = level_period;
    result_data = timed_round_finish_label;
    if (level_period < 16) {
        spawn_period = 16;
    }
    target_y = &town_motion_state.y.v;
    if (*target_y > 0x03200000) {
        *target_y = 0x03200000;
    }
    switch (self->state) {
    case 0:
    case 1:
        if (self->timer % spawn_period == 0) {
            if (self->count > 0 ||
                (self->state == 1 && (self->flags & 4))) {
                self->phase = (self->phase + 1) & 3;
                self->timer = 0;
                if (self->state == 0) {
                    self->count--;
                }
                obj = allocate_list_node_800374FC(0x136, &scene_object_factory_data);
                if (obj != 0) {
                    obj->update_callback = animate_falling_timed_object;
                    register_node_8003BC18(obj, score_sprite_draw_callback_address);
                    part = obj->sprite;
                    actor = NODE_BODY(obj);
                    obj->position->x.v = 0x03200000;
                    obj->position->y.v = 0x02E00000;
                    obj->position->z.v = 0xFFFC0000;
                    actor->tail.falling.path = self->phase;
                    actor->tail.falling.owner = self;
                    part->scale_x = part->scale_y = ONE;
                    part->depth_bias = -0x100;
                    select_record_entry_and_value_80034A1C(part, falling_timed_object_spawn_frames, 0);
                    part->color.word = COLOR_NEUTRAL;
                }
                self->flags |= 1;
            }
        }
        self->timer++;
        if (self->flags & 1) {
            break;
        }
        if (self->count > 0) {
            break;
        }
        if (self->flags & 4) {
            self->state = 2;
            break;
        }
                        /* fall through */
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = raise_object_flag_when_countdown_expires;
            register_node_8003BC18(obj, menu_entry_draw_callback_address);
            label->x = 0x7C;
            label->y = 0x78;
            label->clut = 0x7C80;
            label->color = 0x00808080;
            label->text = result_data;
            label->ticks = 0x96;
        }
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            register_node_8003BC18(obj, menu_cursor_object_template);
            panel->x = 0x74;
            panel->y = 0x74;
            panel->width = 0x58;
            panel->height = 0x10;
            panel->color = 0x00101010;
            panel->ticks = 0x96;
            panel->flags |= 1;
        }
        self->timer = 0x96;
        self->state = 3;
        break;

    case 2:
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = raise_object_flag_when_countdown_expires;
            register_node_8003BC18(obj, menu_entry_draw_callback_address);
            label->x = 0x80;
            label->y = 0x78;
            label->clut = 0x7C80;
            label->text = gym_survival_label;
            label->color = 0x00808080;
            label->ticks = 0x96;
        }
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            register_node_8003BC18(obj, menu_cursor_object_template);
            panel->x = 0x78;
            panel->y = 0x74;
            panel->width = 0x50;
            panel->height = 0x10;
            panel->color = 0x00101010;
            panel->ticks = 0x96;
            panel->flags |= 1;
        }
        self->state = 4;
        self->timer = 0x64;
        break;

    case 4:
        self->timer--;
        if (self->timer >= 0) {
            break;
        }
        self->timer = 0;
        self->state = 1;
        break;

    case 3:
        self->timer--;
        if (self->timer >= 0) {
            break;
        }
        if (GAME_STATE->best_score_339C < self->value) {
            GAME_STATE->best_score_339C = self->value;
            set_resident_bit_80050BFC(0x553);
        } else {
            clear_resident_bit_80050BD8(0x553);
        }
        clear_alternate_texture_regions_8003F75C(1);
        {
            u16 *flags = &NODE_HEADER(self)->flags;
            *flags |= NODE_REMOVE;
        }
        self->flags |= 2;
        scene_object_flags |= 0x8000;
        break;

    default:
        break;
    }
    self->flags &= 0xFFFE;
}
