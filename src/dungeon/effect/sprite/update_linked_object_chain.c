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

#include "slus/gp_shared_81510.h"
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




/* Head of an object chain: rises, gathers at the player, then runs up to 7 tiles ahead with fire attacks and fades.
 * The others copy it. */
void update_linked_chain_fire_attack(LinkedObjectChainBody *effect_in, ObjectPosition *motion, SpriteFrameState *sprite_in) {
    SpriteFrameState *sprite;
    s32 x_step;
    s32 end_frame;
    SpriteFrameState *resident_sprite;
    ObjectPosition *head_position;
    ActorRecord *source_data_2;
    u16 linked_flags;
    ObjectFlagBlock *linked_global;
    s16 frame_toggle;
    s16 next_z;
    s32 delta_x;
    s32 delta_y;
    s32 target_x;
    struct SpritePartCommand *transform_result;
    s32 tile_component;
    s32 probe_y;
    ActorRecord *target_actor;
    s16 steps_left;
    s8 frame;
    u8 brightness;
    u8 next_brightness;
    u8 start_tile_y;
    ObjectNodeHeader *head;
    SpriteFrameState *linked_sprite;

    head = effect_in->head;
    sprite = sprite_in;
    sprite_effect_update_count++;
    if (head == NULL) {
        step_entry_index_within_bounds(sprite, &effect_in->frame_step, effect_in->first_frame,
            effect_in->last_frame);
        func_80026548(&effect_in->transform, sprite->frame_entry);
        switch (effect_in->phase) {
        case 0:
            motion->z.v += WORLD_UNITS(-1);
            brightness = sprite->color.c.r;
            next_brightness = brightness + ((COLOR_NEUTRAL_LEVEL - brightness) / effect_in->ticks_left);
            sprite->color.c.r = next_brightness;
            sprite->color.c.b = next_brightness;
            sprite->color.c.g = next_brightness;
            frame_toggle = (effect_in->ticks_left ^ 1) & 1;
            effect_in->frame_step = frame_toggle;
            effect_in->ticks_left--;
            if ((effect_in->ticks_left <= 0) && (sprite->flags & SPRITE_ANIM_ENDED)) {
                end_frame = 8;
                source_data_2 = dungeon_player_actor;
                effect_in->first_frame = end_frame;
                effect_in->last_frame = 0xF;
                effect_in->frame_step = 1;
                effect_in->ground_height = source_data_2->creature.ground_height;
                effect_in->direction = FACING_DIRECTION(source_data_2->creature.facing);
                resident_sprite = &reference_tile_object;
                effect_in->tile_x = resident_sprite->tile_x;
                start_tile_y = resident_sprite->tile_y;
                effect_in->steps_left = end_frame;
                effect_in->ticks_left = 3;
                effect_in->phase++;
                effect_in->tile_y = start_tile_y;
            }
            break;
        case 1:
            sprite = &reference_tile_object;

            transform_result = get_sprite_attachment_offset(sprite->source, sprite, &effect_in->position_offset, 0);
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0 || transform_result == 0
                || (sprite->flags & SPRITE_OFFSCREEN) != 0) {
                if (reference_tile_object.flags & SPRITE_OFFSCREEN) {
                    motion->x.w.i = view_reference_entity.x.w.i;
                    motion->y.w.i = view_reference_entity.y.w.i;
                    motion->z.w.i = view_reference_entity.z.w.i - 0x10;
                }
                effect_in->ticks_left = 0;
                effect_in->phase++;
            } else {
                motion->x.w.i =
                    view_reference_entity.x.w.i + effect_in->position_offset.vx;
                motion->y.w.i =
                    view_reference_entity.y.w.i + effect_in->position_offset.vy;
                motion->z.w.i =
                    view_reference_entity.z.w.i + effect_in->position_offset.vz;
            }
            break;
        case 2:
            if (effect_in->ticks_left == 0) {
                probe_y = effect_in->tile_y;
                tile_component = tile_center(effect_in->tile_x) & 0xFFE0;
                if (is_next_tile_blocked_or_without_floor(tile_component, tile_center(probe_y),
                    effect_in->ground_height - 0x20, effect_in->direction << DIRECTION_SHIFT) != 0
                    || (steps_left = effect_in->steps_left - 1,
                        effect_in->steps_left = steps_left, steps_left <= 0)) {
                    effect_in->phase = LINKED_CHAIN_FADE;
                    motion->velocity_x.w.i =
                        dir_step_x[effect_in->direction] * 8;
                    motion->velocity_y.w.i =
                        dir_step_y[effect_in->direction] * 8;
                    x_step = 8;
                    motion->velocity_z.w.i = x_step;
                    effect_in->ticks_left = x_step;
                } else {
                    effect_in->tile_x += dir_step_x[effect_in->direction];
                    effect_in->tile_y += dir_step_y[effect_in->direction];
                    effect_in->ticks_left = 3;
                }
            }
            target_x = tile_origin(effect_in->tile_x);
            delta_x = motion->x.w.i - TILE_SIZE / 2;
            motion->x.w.i += (target_x - delta_x) / effect_in->ticks_left;
            tile_component = effect_in->tile_y;
            tile_component <<= TILE_SHIFT;
            delta_y = motion->y.w.i - TILE_SIZE / 2;
            tile_component -= delta_y;
            tile_component /= effect_in->ticks_left;
            next_z = motion->z.w.i + 5;
            motion->z.w.i = next_z;
            motion->y.w.i += tile_component;
            if ((effect_in->ground_height - 0x10) < next_z) {
                motion->z.w.i =
                    (effect_in->ground_height - 0x10);
            }
            effect_in->ticks_left--;
            if (effect_in->ticks_left == 2) {
                target_actor = find_eligible_entry_at_coordinates(dungeon_player_actor, (u16) effect_in->tile_x,
                    (u16) effect_in->tile_y);
                if (target_actor != 0) {
                    apply_attack_power_and_element_effects(target_actor, 0xC, linked_effect_chain_attack_option, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                        effect_in->direction << DIRECTION_SHIFT, linked_effect_chain_caster[0], 5);
                }
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, 0xF0);
            break;
        case 0x10:
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
            motion->velocity_x.v -= motion->velocity_x.v
            >> 2;
            motion->velocity_y.v -= motion->velocity_x.v
            >> 2;
            if ((effect_in->ground_height - 0x10)
                < motion->z.w.i) {
                motion->z.w.i =
                    (effect_in->ground_height - 0x10);
            }
            sprite->color.c.r -= sprite->color.c.r / effect_in->ticks_left;
            sprite->color.c.g -= sprite->color.c.g / effect_in->ticks_left;
            sprite->color.c.b -= sprite->color.c.b / effect_in->ticks_left;
            effect_in->ticks_left--;
            if (effect_in->ticks_left <= 0) {
                linked_effect_chain_updated[0] = 0;
                linked_flags = NODE_HEADER(effect_in)->flags;
                linked_global = &object_flag_block;
                linked_flags |= NODE_REMOVE;
                NODE_HEADER(effect_in)->flags = linked_flags;
                linked_global->flags |= OBJECT_REMOVE_PENDING;
                return;
            }
            frame = sprite->frame_index;
            if (frame == effect_in->last_frame) {
                effect_in->frame_step = -1;
            } else if (frame == effect_in->first_frame) {
                effect_in->frame_step = 1;
            }
            spawn_paired_random_effects(NODE_HEADER(effect_in), effect_in->direction, 0xF0);
            break;
        }
    } else {
        if (head->flags & NODE_REMOVE) {
            linked_flags = NODE_HEADER(effect_in)->flags;
            linked_global = &object_flag_block;
            linked_flags |= NODE_REMOVE;
            NODE_HEADER(effect_in)->flags = linked_flags;
            linked_global->flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        head_position = head->position;
        motion->x.w.i = head_position->x.w.i;
        motion->y.w.i = head_position->y.w.i;
        motion->z.w.i = head_position->z.w.i;
        linked_sprite = effect_in->head->sprite;
        func_800266D0(sprite, linked_sprite->frame_index);
        func_80026548(&effect_in->transform, sprite->frame_entry);
        sprite->scale_x = linked_sprite->scale_x;
        sprite->scale_y = linked_sprite->scale_y;
        sprite->offset_x = linked_sprite->offset_x;
        sprite->color.word = linked_sprite->color.word;
        sprite->angle_x = linked_sprite->angle_x;
        sprite->angle_y = linked_sprite->angle_y;
        sprite->angle_z = linked_sprite->angle_z;
    }
    if (effect_in->draw_registered == 0) {
        register_node(NODE_HEADER(effect_in), draw_linked_model_chain);
        effect_in->draw_registered++;
    }
}
