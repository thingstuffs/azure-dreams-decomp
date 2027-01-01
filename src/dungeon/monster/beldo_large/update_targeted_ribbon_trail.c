/* Targeted ribbon motion, interpolated trail particles, and fading trail segments. */
#include "shared/object_node.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "engine/node.h"
#include "slus.h"
#include "shared/direction.h"

/* Move a ribbon that slows, then dashes at its target, with trail and particles; on tick 12 of the dash the player
 * reacts to the hit. */
void update_targeted_ribbon_trail(TargetedRibbonBody *ribbon, ObjectPosition *origin, SpriteFrameState *ribbon_sprite) {
    ObjectPosition *target = ribbon->target;
    ObjectNodeHeader *node;
    RibbonSegmentBody *segment;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    s16(*trail)[RIBBON_EDGE_VERTICES][3];
    s32 x;
    s32 y;
    s32 z;
    s32 aim_start_ticks;
    s32 z_compensation;
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;
    s32 steps;
    s32 row;
    s32 endpoint;
    s32 axis;
    s32 i;

    switch (ribbon->phase) {
    case TARGETED_RIBBON_START:
        ribbon->velocity_x = ribbon->velocity_x * 4 / 5;
        ribbon->velocity_y = ribbon->velocity_y * 4 / 5;
        ribbon->velocity_z = ribbon->velocity_z * 4 / 5;
        aim_start_ticks = 0;
        if (ribbon->ribbon_index == TARGET_RIBBON_RED) {
            aim_start_ticks = 70;
        }
        if (ribbon->ribbon_index == TARGET_RIBBON_GREEN) {
            aim_start_ticks = 50;
        }
        if (ribbon->ribbon_index == TARGET_RIBBON_BLUE) {
            aim_start_ticks = 30;
        }
        if (aim_start_ticks >= ribbon->ticks_left) {
            ribbon->phase++;
            ribbon->acceleration_x = (target->x.v - ribbon->velocity_x * 20 -
                                      (origin->x.v + (ribbon_vertices[ribbon->ribbon_index][0][0][0] << 17))) >>
                                     7;
            ribbon->acceleration_y = (target->y.v - ribbon->velocity_y * 20 -
                                      (origin->y.v + (ribbon_vertices[ribbon->ribbon_index][0][0][1] << 17))) >>
                                     7;
            z_compensation = ribbon->velocity_z * 20 + 0x200000;
            ribbon->acceleration_z = (target->z.v - z_compensation -
                                      (origin->z.v + (ribbon_vertices[ribbon->ribbon_index][0][0][2] << 17))) >>
                                     7;
            ribbon->phase_ticks = 0;
        }
        break;
    case TARGETED_RIBBON_STRIKE:
        ribbon->phase_ticks++;
        if (ribbon->phase_ticks == 12) {
            create_ribbon_head_sprite(ribbon, origin, ribbon_sprite);
            ((PlayerRecord *)primary_actor_record)->damage_reaction_flags |= PLAYER_DAMAGE_REACTION_DUE;
            primary_actor_record->creature.movement_facing = primary_actor_record->creature.facing + ANGLE_HALF_TURN;
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_IMPACT_1);
        }
        if (ribbon->phase_ticks >= 16) {
            ribbon->ticks_left = 0;
        }
        ribbon->velocity_x += ribbon->acceleration_x;
        ribbon->velocity_y += ribbon->acceleration_y;
        ribbon->velocity_z += ribbon->acceleration_z;
        break;
    }
    ribbon_vertices[ribbon->ribbon_index][0][0][0] += ribbon->velocity_x / 65536;
    ribbon_vertices[ribbon->ribbon_index][0][0][1] += ribbon->velocity_y / 65536;
    ribbon_vertices[ribbon->ribbon_index][0][0][2] += ribbon->velocity_z / 65536;
    ribbon_vertices[ribbon->ribbon_index][0][1][0] += ribbon->velocity_x / 65536;
    ribbon_vertices[ribbon->ribbon_index][0][1][1] += ribbon->velocity_y / 65536;
    ribbon_vertices[ribbon->ribbon_index][0][1][2] += ribbon->velocity_z / 65536;
    for (endpoint = 0; endpoint < RIBBON_EDGE_VERTICES; endpoint++) {
        for (axis = 0; axis < 3; axis++) {
            if (ribbon_vertices[ribbon->ribbon_index][0][endpoint][axis] > 400) {
                ribbon_vertices[ribbon->ribbon_index][0][endpoint][axis] = 400;
            }
            if (ribbon_vertices[ribbon->ribbon_index][0][endpoint][axis] < -400) {
                ribbon_vertices[ribbon->ribbon_index][0][endpoint][axis] = -400;
            }
        }
    }
    for (i = RIBBON_LAST_SAMPLE; i > 0; i--) {
        for (endpoint = 0; endpoint < RIBBON_EDGE_VERTICES; endpoint++) {
            for (axis = 0; axis < 3; axis++) {
                ribbon_vertices[ribbon->ribbon_index][i][endpoint][axis] =
                    ribbon_vertices[ribbon->ribbon_index][i - 1][endpoint][axis];
            }
        }
    }
    delta_x =
        ribbon_vertices[ribbon->ribbon_index][0][0][0] + ribbon_vertices[ribbon->ribbon_index][0][1][0] -
        (ribbon_vertices[ribbon->ribbon_index][2][0][0] +
         ribbon_vertices[ribbon->ribbon_index][2][1][0]);
    delta_y =
        ribbon_vertices[ribbon->ribbon_index][0][0][1] + ribbon_vertices[ribbon->ribbon_index][0][1][1] -
        (ribbon_vertices[ribbon->ribbon_index][2][0][1] +
         ribbon_vertices[ribbon->ribbon_index][2][1][1]);
    delta_z =
        ribbon_vertices[ribbon->ribbon_index][0][0][2] + ribbon_vertices[ribbon->ribbon_index][0][1][2] -
        (ribbon_vertices[ribbon->ribbon_index][2][0][2] +
         ribbon_vertices[ribbon->ribbon_index][2][1][2]);
    steps = 10;
    if (ribbon->phase == TARGETED_RIBBON_START) {
        steps = 3;
    }
    for (i = 1; i < steps + 1; i++) {
        trail = ribbon_vertices[ribbon->ribbon_index];
        x = trail[2][0][0] + trail[2][1][0] + delta_x * i / steps;
        y = trail[2][0][1] + trail[2][1][1] + delta_y * i / steps;
        z = trail[2][0][2] + trail[2][1][2] + delta_z * i / steps;
        create_jittered_child_effect(NODE_HEADER(ribbon), ribbon_sprite->color.word, 10, x, y, z);
    }
    if (ribbon_vertices[ribbon->ribbon_index][0][0][0] != 400 &&
        ribbon_vertices[ribbon->ribbon_index][0][0][1] != 400 &&
        ribbon_vertices[ribbon->ribbon_index][0][0][2] != 400) {
        for (row = 0; row < RIBBON_SEGMENT_COUNT; row++) {
            node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (node != NULL) {
                segment = NODE_BODY(node);
                segment->ticks_left = 1;
                segment->unk_1A = 1;
                node->update_callback = expire_ribbon_segment;
                register_node(node, &draw_linked_ribbon_center_lines);
                sprite = node->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = node->position;
                position->x.v = origin->x.v;
                position->y.v = origin->y.v;
                position->z.v = origin->z.v;
                sprite = node->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                for (i = 0; i < 4; i++) {
                    segment->colors[i].c.r = ribbon_sprite->color.c.r * (RIBBON_SAMPLE_COUNT - row) /
                                             RIBBON_SAMPLE_COUNT;
                    segment->colors[i].c.g = ribbon_sprite->color.c.g * (RIBBON_SAMPLE_COUNT - row) /
                                             RIBBON_SAMPLE_COUNT;
                    segment->colors[i].c.b = ribbon_sprite->color.c.b * (RIBBON_SAMPLE_COUNT - row) /
                                             RIBBON_SAMPLE_COUNT;
                }
                sprite->depth_bias = 0;
                select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
                for (endpoint = 0; endpoint < RIBBON_EDGE_VERTICES; endpoint++) {
                    for (axis = 0; axis < 3; axis++) {
                        segment->vertices[endpoint][axis] = ribbon_vertices[ribbon->ribbon_index][row][endpoint][axis];
                        segment->vertices[endpoint + RIBBON_EDGE_VERTICES][axis] =
                            ribbon_vertices[ribbon->ribbon_index][row + 1][endpoint][axis];
                    }
                }
            }
        }
    }
    ribbon->ticks_left--;
    if (ribbon->ticks_left <= 0) {
        NODE_MARK_REMOVE(ribbon);
    }
}
