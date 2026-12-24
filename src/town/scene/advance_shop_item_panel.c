#include "common.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "town/scene/animation.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/score_sprite_data.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"

/* Per-frame shop-panel step: advance the panel's mode machine and spawn its sparkle particles. */
void advance_shop_item_panel(RisingScorePanel *panel, ObjectPosition *position, SpriteFrameState *sprite)
{
    TownScoreCounterBody *base;
    RisingEffectObject local;
    ScoreTimingStep *cell;
    ScoreColumnMotion *record;
    u16 bits;
    s32 dispatch;
    s32 i;
    s32 value0;
    s32 value;
    s32 next_value;
    s32 x;
    u32 random;
    s32 case_0_height;
    s32 case_3_height;
    s32 position_base;
    s32 height0;
    s32 height_raw;

    base = panel->score;

    if (panel->flags & 2) {
        if (sprite->color.c.r != 0) {
            sprite->color.word += 0xFFFEFEFF;
        }
    }

    bits = base->flags;
    base->flags = bits | 2;
    if (panel->flags & 1) {
        base->flags = bits | 6;
    }

    advance_sprite_animation_and_textures_8003EA54(sprite);

    if (panel->flags & 4) {
        if (sprite->frame_entry == shop_panel_sprite_entries) {
            select_record_entry_and_value_80034A1C(sprite, shop_panel_alternate_sprite_entries, 0);
        }
    }

    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value_80034A1C(sprite, shop_panel_sprite_entries, 0);
    }

    dispatch = panel->mode;
    switch (dispatch) {
    case 0:
        value0 = position->z.v;
        if (value0 > 0) {
            i = 3;
            position->z.v = value0 + position->velocity_z.v;
            case_0_height = 0x80000;
            while (i >= 0) {
                i--;
                x = rand_80071494() & 0xFF;
                x -= 0x80;
                x <<= 14;
                x += position->x.v;
                random = rand_80071494();
                height0 = position->y.v;
                height0 += case_0_height;
                create_colored_object_at_position(0x00808080, x, height0,
                              (random & 0xF) << 16);
            }
            break;
        }
        position->z.v = 0;
        position->velocity_z.v = 0;
        panel->mode = 1;
        break;

    case 1:
        if (!(base->flags & 1)) {
            break;
        }
        cell = &town_display_timing_table[base->area][base->index];
        record = &cell->columns[panel->column];
        local.timer = record->timer;
        local.velocity_x = record->velocity_x;
        local.accel_x = record->accel_x;
        local.mode = 0;
        local.flags = 0;
        local.root = panel;
        create_rising_score_sprite(&local, position->y.v, 0);
        break;

    case 2:
        panel->timer--;
        if (panel->timer > 0) {
            break;
        }
        if (panel->column == 0) {
            create_value_object(0x5A);
        }
        position->velocity_z.v = 0x40000;
        panel->mode = 3;
        break;

    case 3:
        value = position->z.v;
        if (value <= 0x7FFFFF) {
            next_value = value + position->velocity_z.v;
            position->z.v = next_value;
            if (next_value <= 0x3FFFFF) {
                i = 3;
                position_base = 0x05600000;
                case_3_height = 0x80000;
                for (; i >= 0; i--) {
                    u32 colour;
                    s32 pos_x;
                    u32 spin;

                    x = rand_80071494() & 0xFF;
                    x -= 0x80;
                    x <<= 14;
                    x += position_base;
                    random = rand_80071494();
                    colour = 0x00808080;
                    pos_x = x;
                    spin = (random & 0xF) << 16;
                    height_raw = position->y.v;
                    create_colored_object_at_position(colour, pos_x, height_raw + case_3_height, spin);
                }
            }
        } else {
            panel->timer = 2;
            panel->mode = 4;
        }
        break;

    case 4:
        panel->timer--;
        if (panel->timer > 0) {
            break;
        }
        unlink_scene_list_node_8023FB18(&panel->work[0]);
        {
            u16 *flags = &NODE_HEADER(panel)->flags;
            *flags |= NODE_REMOVE;
        }
        scene_object_flags |= 0x8000;
    }

cleanup:
    panel->flags &= 0xFFFD;
}
