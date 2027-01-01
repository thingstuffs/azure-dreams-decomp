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
#include "engine/graphics.h"
#include "engine/text.h"

/* Runs the older mole game: lets the moles appear, shows the result and keeps the best score. */
void old_mole_update_controller(MoleGameController *self) {
    char *finish_text;
    s16 raw_spawn_period;
    s16 spawn_period;
    s32 *player_y;
    ObjectNodeHeader *obj;
    SpriteFrameState *mole_sprite;
    MoleActorBody *mole;
    TextGlyphBody *label;
    MenuLineBody *panel;

    raw_spawn_period = 42 - self->moles_surfaced / 6;
    spawn_period = raw_spawn_period;
    finish_text = timed_round_finish_label;
    if (raw_spawn_period < 16) {
        spawn_period = 16;
    }
    player_y = &town_motion_state.y.v;
    if (*player_y > 0x03200000) {
        *player_y = 0x03200000;
    }
    switch (self->state) {
    case MOLE_GAME_ROUND:
    case MOLE_GAME_SURVIVAL:
        if (self->timer % spawn_period == 0) {
            if (self->spawns_left > 0 ||
                (self->state == MOLE_GAME_SURVIVAL && (self->flags & MOLE_GAME_NONE_MISSED))) {
                self->hole_index = (self->hole_index + 1) & MOLE_PATH_INDEX_MASK;
                self->timer = 0;
                if (self->state == MOLE_GAME_ROUND) {
                    self->spawns_left--;
                }
                obj = old_minigame_allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &old_minigame_node_list);
                if (obj != NULL) {
                    obj->update_callback = old_mole_update_mole;
                    old_minigame_register_node(obj, old_minigame_project_sprite_chain);
                    mole_sprite = obj->sprite;
                    mole = NODE_BODY(obj);
                    obj->position->x.v = WORLD_UNITS(800);
                    obj->position->y.v = WORLD_UNITS(736);
                    obj->position->z.v = WORLD_UNITS(-4);
                    mole->hole = self->hole_index;
                    mole->controller = self;
                    mole_sprite->scale_x = mole_sprite->scale_y = ONE;
                    mole_sprite->depth_bias = -256;
                    old_minigame_select_record_entry_and_value(mole_sprite, old_mole_spawn_frames, 0);
                    mole_sprite->color.word = COLOR_NEUTRAL;
                }
                self->flags |= MOLE_GAME_MOLE_ALIVE;
            }
        }
        self->timer++;
        if (self->flags & MOLE_GAME_MOLE_ALIVE) {
            break;
        }
        if (self->spawns_left > 0) {
            break;
        }
        if (self->flags & MOLE_GAME_NONE_MISSED) {
            self->state = MOLE_GAME_BEGIN_SURVIVAL;
            break;
        }
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            label = NODE_BODY(obj);
            obj->update_callback = old_mole_retire_on_countdown;
            old_minigame_register_node(obj, old_minigame_build_text_glyph_sprites);
            label->x = 124;
            label->y = 120;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->color = COLOR_NEUTRAL;
            label->text = finish_text;
            label->timer = 150;
        }
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            old_minigame_register_node(obj, old_minigame_build_menu_line_tile_packets);
            panel->panel.x = 116;
            panel->panel.y = 116;
            panel->panel.width = 88;
            panel->panel.height = 16;
            panel->panel.color = MOLE_NOTICE_BACKGROUND;
            panel->timer = 150;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        self->timer = 150;
        self->state = MOLE_GAME_END;
        break;

    case MOLE_GAME_BEGIN_SURVIVAL:
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            label = NODE_BODY(obj);
            obj->update_callback = old_mole_retire_on_countdown;
            old_minigame_register_node(obj, old_minigame_build_text_glyph_sprites);
            label->x = 128;
            label->y = 120;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->text = old_mole_second_round_label;
            label->color = COLOR_NEUTRAL;
            label->timer = 150;
        }
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            panel = NODE_BODY(obj);
            obj->update_callback = D_8052BC80;
            old_minigame_register_node(obj, old_minigame_build_menu_line_tile_packets);
            panel->panel.x = 120;
            panel->panel.y = 116;
            panel->panel.width = 80;
            panel->panel.height = 16;
            panel->panel.color = MOLE_NOTICE_BACKGROUND;
            panel->timer = 150;
            panel->panel.flags |= MENU_LINE_SEMI_TRANS;
        }
        self->state = MOLE_GAME_WAIT_SURVIVAL;
        self->timer = 100;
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
        if (GAME_STATE->old_mole_best_score < self->score) {
            GAME_STATE->old_mole_best_score = self->score;
            old_minigame_set_resident_bit(F_sbs09_pad06); /* a new best score */
        } else {
            old_minigame_clear_resident_bit(F_sbs09_pad06);
        }
        old_minigame_clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
        NODE_SET_REMOVE(self);
        self->flags |= MOLE_GAME_OVER;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;

    default:
        break;
    }
    self->flags &= 0xFFFF & ~MOLE_GAME_MOLE_ALIVE;
}
