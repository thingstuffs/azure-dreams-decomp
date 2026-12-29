/* Targeted ribbon motion, interpolated trail particles, and fading trail segments. */
#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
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
void update_targeted_ribbon_trail(TargetedRibbonBody *effect_data, ObjectPosition *origin, SpriteFrameState *ribbon_sprite) {
    ObjectPosition *target = effect_data->target;
    ObjectNodeHeader *node;
    RibbonSegmentBody *segment;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    s16 (*trail)[2][3];
    s32 x;
    s32 y;
    s32 z;
    s32 threshold;
    s32 z_compensation;
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;
    s32 steps;
    s32 row;
    s32 pair;
    s32 axis;
    s32 i;

    switch (effect_data->phase) {
    case 0:
        effect_data->velocity_x = effect_data->velocity_x * 4 / 5;
        effect_data->velocity_y = effect_data->velocity_y * 4 / 5;
        effect_data->velocity_z = effect_data->velocity_z * 4 / 5;
        threshold = 0;
        if (effect_data->ribbon_index == 0) {
            threshold = 0x46;
        }
        if (effect_data->ribbon_index == 1) {
            threshold = 0x32;
        }
        if (effect_data->ribbon_index == 2) {
            threshold = 0x1E;
        }
        if (threshold >= effect_data->ticks_left) {
            effect_data->phase++;
            effect_data->acceleration_x = (target->x.v - effect_data->velocity_x * 20 -
                                           (origin->x.v +
                                            (ribbon_vertices[effect_data->ribbon_index][0][0][0] << 17))) >> 7;
            effect_data->acceleration_y = (target->y.v - effect_data->velocity_y * 20 -
                                           (origin->y.v +
                                            (ribbon_vertices[effect_data->ribbon_index][0][0][1] << 17))) >> 7;
            z_compensation = effect_data->velocity_z * 20 + 0x200000;
            effect_data->acceleration_z = (target->z.v - z_compensation -
                                           (origin->z.v +
                                            (ribbon_vertices[effect_data->ribbon_index][0][0][2] << 17))) >> 7;
            effect_data->phase_ticks = 0;
        }
        break;
    case 1:
        effect_data->phase_ticks++;
        if (effect_data->phase_ticks == 0xC) {
            create_ribbon_head_sprite(effect_data, origin, ribbon_sprite);
            ((PlayerRecord *)primary_actor_record)->damage_reaction_flags |= PLAYER_DAMAGE_REACTION_DUE;
            primary_actor_record->creature.movement_facing = primary_actor_record->creature.facing + ANGLE_HALF_TURN;
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_IMPACT_1);
        }
        if (effect_data->phase_ticks >= 0x10) {
            effect_data->ticks_left = 0;
        }
        effect_data->velocity_x += effect_data->acceleration_x;
        effect_data->velocity_y += effect_data->acceleration_y;
        effect_data->velocity_z += effect_data->acceleration_z;
        break;
    }
    ribbon_vertices[effect_data->ribbon_index][0][0][0] += effect_data->velocity_x / 65536;
    ribbon_vertices[effect_data->ribbon_index][0][0][1] += effect_data->velocity_y / 65536;
    ribbon_vertices[effect_data->ribbon_index][0][0][2] += effect_data->velocity_z / 65536;
    ribbon_vertices[effect_data->ribbon_index][0][1][0] += effect_data->velocity_x / 65536;
    ribbon_vertices[effect_data->ribbon_index][0][1][1] += effect_data->velocity_y / 65536;
    ribbon_vertices[effect_data->ribbon_index][0][1][2] += effect_data->velocity_z / 65536;
    for (pair = 0; pair < 2; pair++) {
        for (axis = 0; axis < 3; axis++) {
            if (ribbon_vertices[effect_data->ribbon_index][0][pair][axis] > 400) {
                ribbon_vertices[effect_data->ribbon_index][0][pair][axis] = 400;
            }
            if (ribbon_vertices[effect_data->ribbon_index][0][pair][axis] < -400) {
                ribbon_vertices[effect_data->ribbon_index][0][pair][axis] = -400;
            }
        }
    }
    for (i = 7; i > 0; i--) {
        for (pair = 0; pair < 2; pair++) {
            for (axis = 0; axis < 3; axis++) {
                ribbon_vertices[effect_data->ribbon_index][i][pair][axis] =
                    ribbon_vertices[effect_data->ribbon_index][i - 1][pair][axis];
            }
        }
    }
    delta_x =
        ribbon_vertices[effect_data->ribbon_index][0][0][0] + ribbon_vertices[effect_data->ribbon_index][0][1][0] -
              (ribbon_vertices[effect_data->ribbon_index][2][0][0] +
               ribbon_vertices[effect_data->ribbon_index][2][1][0]);
    delta_y =
        ribbon_vertices[effect_data->ribbon_index][0][0][1] + ribbon_vertices[effect_data->ribbon_index][0][1][1] -
              (ribbon_vertices[effect_data->ribbon_index][2][0][1] +
               ribbon_vertices[effect_data->ribbon_index][2][1][1]);
    delta_z =
        ribbon_vertices[effect_data->ribbon_index][0][0][2] + ribbon_vertices[effect_data->ribbon_index][0][1][2] -
              (ribbon_vertices[effect_data->ribbon_index][2][0][2] +
               ribbon_vertices[effect_data->ribbon_index][2][1][2]);
    steps = 10;
    if (effect_data->phase == 0) {
        steps = 3;
    }
    for (i = 1; i < steps + 1; i++) {
        trail = ribbon_vertices[effect_data->ribbon_index];
        x = trail[2][0][0] + trail[2][1][0] + delta_x * i / steps;
        y = trail[2][0][1] + trail[2][1][1] + delta_y * i / steps;
        z = trail[2][0][2] + trail[2][1][2] + delta_z * i / steps;
        create_jittered_child_effect(NODE_HEADER(effect_data), ribbon_sprite->color.word, 10, x, y, z);
    }
    if (ribbon_vertices[effect_data->ribbon_index][0][0][0] != 400 &&
        ribbon_vertices[effect_data->ribbon_index][0][0][1] != 400 &&
        ribbon_vertices[effect_data->ribbon_index][0][0][2] != 400) {
        for (row = 0; row < 7; row++) {
            node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (node != NULL) {
                segment = NODE_BODY(node);
                segment->ticks_left = 1;
                segment->unk_1A = 1;
                node->update_callback = expire_ribbon_segment;
                register_node(node, &D_80166D14);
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
                    segment->colors[i].c.r = ribbon_sprite->color.c.r * (8 - row) / 8;
                    segment->colors[i].c.g = ribbon_sprite->color.c.g * (8 - row) / 8;
                    segment->colors[i].c.b = ribbon_sprite->color.c.b * (8 - row) / 8;
                }
                sprite->depth_bias = 0;
                select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
                for (pair = 0; pair < 2; pair++) {
                    for (axis = 0; axis < 3; axis++) {
                        segment->vertices[pair][axis] = ribbon_vertices[effect_data->ribbon_index][row][pair][axis];
                        segment->vertices[pair + 2][axis] = ribbon_vertices[effect_data->ribbon_index][row + 1][pair][axis];
                    }
                }
            }
        }
    }
    effect_data->ticks_left--;
    if (effect_data->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect_data);
    }
}
