#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/effect/sprite.h"

extern void func_80024060();
extern void advance_expanding_spiral(void);

/* Moves to a target cell, runs child effects, and retires the controller. */
void move_to_target_and_run_child_effects(SpiralEffectController *ctrl, ObjectPosition *motion, SpriteFrameState *render_data)
{
    ActorRecord *root;
    ObjectNodeHeader *root_node;
    SpriteFrameState *target_sprite;
    SpriteFrameState *root_sprite;
    ObjectPosition *root_motion;
    ObjectNodeHeader *child;
    ActorRecord *linked_root;
    SVECTOR delta;
    u16 target_cell_x;
    u16 target_cell_y[1];
    long index;
    void *destination;
    s32 diff;
    register void (*child_update)(void);
    s32 origin_coord;
    s32 floor_height;
    u16 cell_x;
    u16 cell_y;
    u16 origin_z;
    s32 state;
    u32 elapsed;

    elapsed = (u16)ctrl->timer;
    state = ctrl->spell.phase;
    root = ctrl->spell.caster;
    ctrl->timer = elapsed + 1;
    switch (state) {
    case 0:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->angle = ((u16)root->facing >> 9) & 7;
        index = 7;
        do {
            ctrl->children[index] = 0;
            index--;
        } while (index >= 0);
        render_data->color.word = 0x00808080;

    case 1:
        root_node = NODE_HEADER(root);
        if (resolve_record_orientation_or_fallback(root_node->sprite->source, root_node->sprite, &delta, 0) == 0) {
            if (!(root_node->sprite->flags & 0x8000)) {
                break;
            }
        }

        root_motion = root_node->position;
        motion->x.w.i = root_motion->x.w.i;
        motion->y.w.i = root_motion->y.w.i;
        origin_z = root_motion->z.w.i;
        motion->z.w.i = origin_z;
        if (!(root_node->sprite->flags & 0x8000)) {
            motion->x.w.i += delta.vx;
            motion->y.w.i += delta.vy;
            motion->z.w.i += delta.vz;
        } else {
            motion->z.w.i = origin_z - 64;
        }
        if (!(*ctrl->spell.context & 0x80)) {
            break;
        }

        ctrl->saved = *motion;
        linked_root = root->target;
        if (linked_root != 0) {
            ObjectPosition *target_motion;

            destination = NODE_HEADER(linked_root)->position;
            target_motion = destination;

            origin_coord = motion->x.w.i;
            delta.vx = __builtin_abs(target_motion->x.w.i - origin_coord);

            delta.vy = __builtin_abs(target_motion->y.w.i - motion->y.w.i);

            linked_root = root->target;
            origin_coord = motion->z.w.i;
            delta.vz = __builtin_abs(linked_root->ground_height - origin_coord);

            linked_root = root->target;
            target_sprite = NODE_HEADER(linked_root)->sprite;
            ctrl->cell_x = target_sprite->tile_x;
            ctrl->cell_y = target_sprite->tile_y;

            ctrl->target[0].v = target_motion->x.v;
            ctrl->target[1].v = target_motion->y.v;
            linked_root = root->target;
            diff = (u16)linked_root->ground_height;
            ctrl->target[2].w.frac = 0;
            ctrl->target[2].w.i = diff;

            motion->velocity_x.v = (ctrl->target[0].v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target[1].v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target[2].v - motion->z.v) / 15;
        } else {
            index = 0;
            root_sprite = root_node->sprite;
            cell_x = root_sprite->tile_x;
            cell_y = root_sprite->tile_y;
            target_cell_x = cell_x;
            target_cell_y[0] = cell_y;

            do {
                if ((s16)check_layer_offset_height(((s16)cell_x << 6) & 0xFFC0,
                                       ((s16)cell_y << 6) & 0xFFC0,
                                       root->ground_height,
                                       (s16)(ctrl->angle << 9)) != 0) {
                    break;
                }

                {
                    s16 *x_step;
                    s32 height;
                    s32 direction;
                    u16 root_z;

                    direction = (s16)ctrl->angle;
                    root_z = (u16)root->ground_height;
                    x_step = &dir_step_x[direction];
                    height = (s16)(root_z - 32);
                    floor_height = sample_terrain_surface_height((((s16)cell_x + *x_step) << 6) + 32 & 0xFFE0,
                                                 (((s16)cell_y + dir_step_y[direction]) << 6) + 32 & 0xFFE0,
                                                 height);
                }
                if ((s16)floor_height >= 513) {
                    break;
                }
                if ((s16)(floor_height - (u16)root->ground_height) < -63) {
                    break;
                }

                {
                    s32 direction;

                    direction = (s16)ctrl->angle;
                    index++;
                    cell_x += dir_step_x[direction];
                    cell_y += dir_step_y[direction];
                    target_cell_x = cell_x;
                    target_cell_y[0] = cell_y;
                }
            } while (index < 8);

            {
                Fixed1616 *target;

                destination = ctrl->target;
                target = destination;
                target[2].v = 0;
                target[1].v = 0;
                ctrl->target[0].v = 0;
                target[0].w.i = ((target_cell_x << 16) >> 10) + 32;
                target[1].w.i = ((target_cell_y[0] << 16) >> 10) + 32;
                target[2].w.i = -1024;
                target[2].w.i = sample_terrain_surface_height((u16)target[0].w.i,
                                               (u16)target[1].w.i, -1024);
                if ((s16)target[2].w.i >= 513) {
                    target[2].w.i = motion->z.w.i + 32;
                }
            }

            motion->velocity_x.v = (ctrl->target[0].v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target[1].v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target[2].v - motion->z.v) / 15;
            ctrl->cell_x = target_cell_x;
            ctrl->cell_y = target_cell_y[0];
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case 2:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        draw_animated_shaded_lines(ctrl, render_data);
        if (ctrl->timer < 15) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        {
            index = 7;
            do {
                ctrl->children[index] = create_expanding_spiral_effect(ctrl, motion, (s16)index);
                index--;
            } while (index >= 0);
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case 3:
        index = 7;
        if (ctrl->timer < 33) {
            break;
        }
        child_update = advance_expanding_spiral;
        ctrl->timer = 0;
        ctrl->spell.phase++;
        {
            do {
                if (ctrl->children[index] != 0) {
                    ctrl->children[index]->update_callback = child_update;
                }
                index--;
            } while (index >= 0);
        }
        break;

    case 4:
        if (ctrl->timer < 17) {
            break;
        }
        func_80024060(ctrl->cell_x, ctrl->cell_y, root, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;
        {
            u32 displaced_child_address;
            u8 *global_page;

            index = 7;
            /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
            global_page = (u8 *)0x80080000;
            /* BYTES: Indexing the removal loop changes the slot load and tail branch. */
            /* Step the biased address as an integer and convert only actual child slot addresses. */
            displaced_child_address = (u32)&ctrl->children[1];
loop_3:
            {
                ObjectNodeHeader **next_child_slot;

                next_child_slot = (ObjectNodeHeader **)(displaced_child_address + 6 * sizeof(ObjectNodeHeader *));
                child = *next_child_slot;
                if (child != 0) {
                    s32 child_flags;
                    s32 global_flags;

                    child_flags = child->flags;
                    global_flags = *(u32 *)(global_page + 0x14A0);
                    child_flags |= 0x8000;
                    global_flags |= 0x8000;
                    child->flags = child_flags;
                    *(u32 *)(global_page + 0x14A0) = global_flags;
                    *next_child_slot = 0;
                }
                index--;
                displaced_child_address -= sizeof(ObjectNodeHeader *);
            }
            if (index >= 0)
                goto loop_3;
        }
        break;

    case 5:
        if (ctrl->active == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_HEADER(ctrl)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

    default:
        break;
    }

    ctrl->active = 0;
}
