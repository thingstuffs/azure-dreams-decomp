#include "script_symbols.h"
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
#include "script_symbols.h"
#include "shared/object_flags.h"


/* Runs the older mole game: lets the moles appear, shows the result and keeps the best score. */
void old_mole_update_controller(FallingSceneController *self) {
    char *result_data;
    s16 level_period;
    s16 spawn_period;
    s32 *target_y;
    ObjectNodeHeader *obj;
    SpriteFrameState *part;
    TownObjectRecord *actor;
    TextGlyphBody *label;
    MenuLineBody *panel;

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
    case MOLE_GAME_ROUND:
    case MOLE_GAME_SURVIVAL:
        if (self->timer % spawn_period == 0) {
            if (self->count > 0 ||
                (self->state == MOLE_GAME_SURVIVAL && (self->flags & MOLE_GAME_NONE_MISSED))) {
                self->phase = (self->phase + 1) & 3;
                self->timer = 0;
                if (self->state == MOLE_GAME_ROUND) {
                    self->count--;
                }
                obj = allocate_list_node_800374FC(0x136, &scene_object_factory_data);
                if (obj != 0) {
                    obj->update_callback = old_mole_update_mole;
                    register_node_8003BC18(obj, project_sprite_chain_8003C558);
                    part = obj->sprite;
                    actor = NODE_BODY(obj);
                    obj->position->x.v = WORLD_UNITS(0x320);
                    obj->position->y.v = WORLD_UNITS(0x2E0);
                    obj->position->z.v = WORLD_UNITS(-4);
                    actor->tail.falling.path = self->phase;
                    actor->tail.falling.owner = self;
                    part->scale_x = part->scale_y = ONE;
                    part->depth_bias = -0x100;
                    select_record_entry_and_value_80034A1C(part, falling_timed_object_spawn_frames, 0);
                    part->color.word = COLOR_NEUTRAL;
                }
                self->flags |= MOLE_GAME_MOLE_ALIVE;
            }
        }
        self->timer++;
        if (self->flags & MOLE_GAME_MOLE_ALIVE) {
            break;
        }
        if (self->count > 0) {
            break;
        }
        if (self->flags & MOLE_GAME_NONE_MISSED) {
            self->state = MOLE_GAME_BEGIN_SURVIVAL;
            break;
        }
                        /* fall through */
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = old_mole_retire_on_countdown;
            register_node_8003BC18(obj, build_text_glyph_sprites_8005860C);
            label->x = 0x7C;
            label->y = 0x78;
            label->clut = CLUT_ID(0, 498);
            label->color = COLOR_NEUTRAL;
            label->text = result_data;
            label->timer = 0x96;
        }
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            register_node_8003BC18(obj, build_menu_line_tile_packets_8005888C);
            panel->panel.x = 0x74;
            panel->panel.y = 0x74;
            panel->panel.width = 0x58;
            panel->panel.height = 0x10;
            panel->panel.color = 0x00101010;
            panel->timer = 0x96;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        self->timer = 0x96;
        self->state = MOLE_GAME_END;
        break;

    case MOLE_GAME_BEGIN_SURVIVAL:
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = old_mole_retire_on_countdown;
            register_node_8003BC18(obj, build_text_glyph_sprites_8005860C);
            label->x = 0x80;
            label->y = 0x78;
            label->clut = CLUT_ID(0, 498);
            label->text = gym_survival_label;
            label->color = COLOR_NEUTRAL;
            label->timer = 0x96;
        }
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            register_node_8003BC18(obj, build_menu_line_tile_packets_8005888C);
            panel->panel.x = 0x78;
            panel->panel.y = 0x74;
            panel->panel.width = 0x50;
            panel->panel.height = 0x10;
            panel->panel.color = 0x00101010;
            panel->timer = 0x96;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        self->state = MOLE_GAME_WAIT_SURVIVAL;
        self->timer = 0x64;
        break;

    case MOLE_GAME_WAIT_SURVIVAL:
        self->timer--;
        if (self->timer >= 0) {
            break;
        }
        self->timer = 0;
        self->state = MOLE_GAME_SURVIVAL;
        break;

    case MOLE_GAME_END:
        self->timer--;
        if (self->timer >= 0) {
            break;
        }
        if (GAME_STATE->old_mole_best_score < self->value) {
            GAME_STATE->old_mole_best_score = self->value;
            set_resident_bit_80050BFC(F_sbs09_pad06); /* a new best score */
        } else {
            clear_resident_bit_80050BD8(F_sbs09_pad06);
        }
        clear_alternate_texture_regions_8003F75C(1);
        {
            u16 *flags = &NODE_HEADER(self)->flags;
            *flags |= NODE_REMOVE;
        }
        self->flags |= MOLE_GAME_OVER;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;

    default:
        break;
    }
    self->flags &= 0xFFFF & ~MOLE_GAME_MOLE_ALIVE;
}
