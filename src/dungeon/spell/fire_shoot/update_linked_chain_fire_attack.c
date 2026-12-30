#include "dungeon/level/tile_flags.h"
#include "dungeon/effect/screen.h"
#include "shared/object_node.h"
#include "shared/dungeon_effect_status.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "shared/entity.h"

#include "shared/sprite_forward_declarations.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/linked_object_chain.h"
#include "dungeon/data.h"
#include "dungeon/effect/mesh_callbacks_api.h"

#include "dungeon/effect/sprite_effect_count_data.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/actor_property_flags.h"

/* The fire chain passes a packed sprite color to spawn_paired_random_effects. */
#define LINKED_CHAIN_SPARK_RED 0xF0 /* Use red sparks both in flight and during the final fade */

/* Head of an object chain: rises, gathers at the player, then runs up to 7 tiles ahead with fire attacks and fades.
 * The others copy it. */
void update_linked_chain_fire_attack(LinkedObjectChainBody *effect_in, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    SpriteFrameState *effect_sprite;
    SpriteFrameState *anchor_sprite;
    s32 speed_or_ticks;
    s32 frame_or_steps;
    SpriteFrameState *resident_sprite;
    ObjectPosition *head_position;
    ActorRecord *anchor_actor;
    s16 frame_toggle;
    s16 next_z;
    s32 corner_x;
    s32 corner_y;
    s32 target_x;
    struct SpritePartCommand *attachment_record;
    s32 probe_x_or_y_step;
    s32 probe_tile_y;
    ActorRecord *target_actor;
    s16 steps_left;
    s8 frame;
    u8 brightness;
    u8 next_brightness;
    ObjectNodeHeader *head;
    SpriteFrameState *linked_sprite;

    head = effect_in->head;
    effect_sprite = sprite;
    sprite_effect_update_count++;
    if (head == NULL) {
        step_entry_index_within_bounds(effect_sprite, &effect_in->frame_step, effect_in->first_frame,
                                       effect_in->last_frame);
        func_80026548(&effect_in->transform, effect_sprite->frame_entry);
        switch (effect_in->phase) {
        case LINKED_CHAIN_APPEAR:
            position->z.v += WORLD_UNITS(-1);
            brightness = effect_sprite->color.c.r;
            next_brightness = brightness + ((COLOR_NEUTRAL_LEVEL - brightness) / effect_in->ticks_left);
            effect_sprite->color.c.r = next_brightness;
            effect_sprite->color.c.b = next_brightness;
            effect_sprite->color.c.g = next_brightness;
            frame_toggle = (effect_in->ticks_left ^ 1) & 1;
            effect_in->frame_step = frame_toggle;
            effect_in->ticks_left--;
            if ((effect_in->ticks_left <= 0) && (effect_sprite->flags & SPRITE_ANIM_ENDED)) {
                frame_or_steps = 8;
                anchor_actor = &dungeon_player_actor->actor;
                effect_in->first_frame = frame_or_steps;
                effect_in->last_frame = LINKED_CHAIN_ATTACK_LAST_FRAME;
                effect_in->frame_step = 1;
                effect_in->ground_height = anchor_actor->creature.ground_height;
                effect_in->direction = FACING_DIRECTION(anchor_actor->creature.facing);
                resident_sprite = &reference_tile_object;
                effect_in->tile_x = resident_sprite->tile_x;
                effect_in->tile_y = resident_sprite->tile_y;
                effect_in->steps_left = frame_or_steps;
                effect_in->ticks_left = 3;
                effect_in->phase++;
            }
            break;
        case LINKED_CHAIN_HOLD:
            anchor_sprite = &reference_tile_object;

            attachment_record =
                get_sprite_attachment_offset(anchor_sprite->source, anchor_sprite, &effect_in->position_offset, 0);
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0 || attachment_record == NULL ||
                (anchor_sprite->flags & SPRITE_OFFSCREEN) != 0) {
                if (reference_tile_object.flags & SPRITE_OFFSCREEN) {
                    position->x.w.i = view_reference_entity.x.w.i;
                    position->y.w.i = view_reference_entity.y.w.i;
                    position->z.w.i = view_reference_entity.z.w.i - 16;
                }
                effect_in->ticks_left = 0;
                effect_in->phase++;
            } else {
                position->x.w.i =
                    view_reference_entity.x.w.i + effect_in->position_offset.vx;
                position->y.w.i =
                    view_reference_entity.y.w.i + effect_in->position_offset.vy;
                position->z.w.i =
                    view_reference_entity.z.w.i + effect_in->position_offset.vz;
            }
            break;
        case LINKED_CHAIN_CROSS_TILES:
            if (effect_in->ticks_left == 0) {
                probe_tile_y = effect_in->tile_y;
                probe_x_or_y_step = tile_center(effect_in->tile_x) & HALF_TILE_COORD_MASK;
                if (is_next_tile_blocked_or_without_floor(probe_x_or_y_step, tile_center(probe_tile_y),
                                                          effect_in->ground_height - HEIGHT_STEP,
                                                          effect_in->direction << DIRECTION_SHIFT) != 0 ||
                    (steps_left = effect_in->steps_left - 1, effect_in->steps_left = steps_left, steps_left <= 0)) {
                    effect_in->phase = LINKED_CHAIN_FADE;
                    position->velocity_x.w.i =
                        dir_step_x[effect_in->direction] * 8;
                    position->velocity_y.w.i =
                        dir_step_y[effect_in->direction] * 8;
                    speed_or_ticks = 8;
                    position->velocity_z.w.i = speed_or_ticks;
                    effect_in->ticks_left = speed_or_ticks;
                } else {
                    effect_in->tile_x += dir_step_x[effect_in->direction];
                    effect_in->tile_y += dir_step_y[effect_in->direction];
                    effect_in->ticks_left = 3;
                }
            }
            target_x = tile_origin(effect_in->tile_x);
            corner_x = position->x.w.i - TILE_SIZE / 2;
            position->x.w.i += (target_x - corner_x) / effect_in->ticks_left;
            probe_x_or_y_step = effect_in->tile_y;
            probe_x_or_y_step <<= TILE_SHIFT;
            corner_y = position->y.w.i - TILE_SIZE / 2;
            probe_x_or_y_step -= corner_y;
            probe_x_or_y_step /= effect_in->ticks_left;
            next_z = position->z.w.i + 5;
            position->z.w.i = next_z;
            position->y.w.i += probe_x_or_y_step;
            if ((effect_in->ground_height - 16) < next_z) {
                position->z.w.i =
                    (effect_in->ground_height - 16);
            }
            effect_in->ticks_left--;
            if (effect_in->ticks_left == 2) {
                target_actor = find_eligible_entry_at_coordinates(&dungeon_player_actor->actor, (u16)effect_in->tile_x,
                                                                  (u16)effect_in->tile_y);
                if (target_actor != NULL) {
                    apply_attack_power_and_element_effects(
                        target_actor, 0xC, linked_effect_chain_attack_option, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                        effect_in->direction << DIRECTION_SHIFT, linked_effect_chain_caster[0], 5);
                }
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, LINKED_CHAIN_SPARK_RED);
            break;
        case LINKED_CHAIN_FADE:
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
            position->velocity_x.v -= position->velocity_x.v >>
                                      2;
            position->velocity_y.v -= position->velocity_x.v >>
                                      2;
            if ((effect_in->ground_height - 16) <
                position->z.w.i) {
                position->z.w.i =
                    (effect_in->ground_height - 16);
            }
            effect_sprite->color.c.r -= effect_sprite->color.c.r / effect_in->ticks_left;
            effect_sprite->color.c.g -= effect_sprite->color.c.g / effect_in->ticks_left;
            effect_sprite->color.c.b -= effect_sprite->color.c.b / effect_in->ticks_left;
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0) {
                linked_effect_chain_updated[0] = LINKED_CHAIN_FINISHED;
                NODE_MARK_REMOVE(effect_in);
                return;
            }
            frame = effect_sprite->frame_index;
            if (frame == effect_in->last_frame) {
                effect_in->frame_step = -1;
            } else if (frame == effect_in->first_frame) {
                effect_in->frame_step = 1;
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, LINKED_CHAIN_SPARK_RED);
            break;
        }
    } else {
        if (head->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(effect_in);
            return;
        }
        head_position = head->position;
        position->x.w.i = head_position->x.w.i;
        position->y.w.i = head_position->y.w.i;
        position->z.w.i = head_position->z.w.i;
        linked_sprite = effect_in->head->sprite;
        func_800266D0(effect_sprite, linked_sprite->frame_index);
        func_80026548(&effect_in->transform, effect_sprite->frame_entry);
        effect_sprite->scale_x = linked_sprite->scale_x;
        effect_sprite->scale_y = linked_sprite->scale_y;
        effect_sprite->offset_x = linked_sprite->offset_x;
        effect_sprite->color.word = linked_sprite->color.word;
        effect_sprite->angle_x = linked_sprite->angle_x;
        effect_sprite->angle_y = linked_sprite->angle_y;
        effect_sprite->angle_z = linked_sprite->angle_z;
    }
    if (effect_in->draw_registered == 0) {
        register_node(NODE_HEADER(effect_in), draw_linked_model_chain);
        effect_in->draw_registered++;
    }
}
