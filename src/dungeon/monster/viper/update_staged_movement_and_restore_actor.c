#include "dungeon/actor.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/record_ptrs.h"
#include "engine/graphics.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgpu.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/viper/attack_trail.h"

/* Updates a staged movement animation, emits effects, and restores the actor at its starting position. */
/* Animates Viper's backward leap and forward strike, draws its attack trail, then returns, spends MP, and
 * rolls a split. */
void update_staged_movement_and_restore_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    ViperTrailWaveTable effect_vectors_a;
    ViperTrailWaveTable effect_vectors_b;
    s32 reverse_facing;
    ActorRecord *actor_handle;
    s32 facing;
    void *has_offset;
    s32 direction_index;
    s32 vertical_speed;
    u32 fade_steps;
    s32 wrapped_facing;
    s32 axis_distance;
    s32 start_coord;
    u16 effect_coord;
    u16 ticks_left;
    u8 state;
    u8 previous_state;
    ViperTrailBody *effect_data;
    ObjectNodeHeader *effect;

    effect_vectors_a = viper_attack_trail_vertical_waves;
    effect_vectors_b = viper_attack_trail_horizontal_waves;
    state = body->action_phase;
    switch (state) {
    default:
        return;
    case 0:
        body->tail.scratch.viper.origin_x = motion->x.w.i;
        body->tail.scratch.viper.origin_y = motion->y.w.i;
        if (sprite->flags & 0x8000) {
            body->action_phase = 5U;
            sprite->flags = (u16) (sprite->flags | 0x6000);
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        facing = (actor->facing >> 9) & 7;
        reverse_facing = facing + 4;
        wrapped_facing = reverse_facing;
        if (reverse_facing < 0) {
            wrapped_facing = facing + 0xB;
        }
        direction_index = reverse_facing - (wrapped_facing & 0x18);
        motion->velocity_x.v = (dir_step_x[direction_index] * 0x30000);
        motion->velocity_y.v = (dir_step_y[direction_index] * 0x30000);
        sprite->frameTable = viper_staged_backstep_frames;
        select_sprite_entry(sprite, viper_staged_backstep_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        previous_state = body->action_phase;
        body->action_phase = (u8) (previous_state + 1);
        return;
    case 1:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = viper_staged_leap_frames;
        select_sprite_entry(sprite, viper_staged_leap_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->height_offset.value = 0;
        body->action_state_flags = (u16) (body->action_state_flags | 8);
        motion->velocity_z.v = 0xFFF40000;
        previous_state = body->action_phase;
        body->action_phase = (u8) (previous_state + 1);
        return;
    case 2:
        vertical_speed = motion->velocity_z.v + 0x20000;
        motion->velocity_z.v = vertical_speed;
        body->height_offset.value = (s32) (body->height_offset.value + vertical_speed);
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        motion->velocity_x.v = ((s32) (0 - motion->velocity_x.v) >> 1);
        motion->velocity_y.v = ((s32) (0 - motion->velocity_y.v) >> 1);
        sprite->frameTable = viper_frame_set_4;
        select_sprite_entry(sprite, viper_frame_set_4[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->action_timer = 7;
        body->action_phase = (u8) (body->action_phase + 1);
        return;
    case 3:
        if (sprite->frame_index < 3) {
            if (resolve_record_orientation_or_fallback(sprite->source, sprite, &body->tail.scratch.viper.sum, 0) == 0) {
                body->tail.scratch.viper.sum.vz = 0U;
                body->tail.scratch.viper.sum.vy = 0U;
                body->tail.scratch.viper.sum.vx = 0U;
            }
            body->tail.scratch.viper.sum.vx = body->tail.scratch.viper.sum.vx + ((u16)motion->x.w.i);
            body->tail.scratch.viper.sum.vy = body->tail.scratch.viper.sum.vy + ((u16)motion->y.w.i);
            body->tail.scratch.viper.sum.vz = body->tail.scratch.viper.sum.vz + ((u16)motion->z.w.i);
        } else {
            effect = allocate_list_node(1, &scene_object_list_anchor.next);
            if (effect != NULL) {
                s32 texture_span;
                s32 light_gray;
                s32 base_gray;

                effect->update_callback = &expire_node_when_counter_below_limit;
                register_node(effect, &draw_fading_linked_quads);
                effect_data = NODE_BODY(effect);
                effect_data->x1 = body->tail.scratch.viper.sum.vx;
                effect_data->y1 = body->tail.scratch.viper.sum.vy;
                effect_data->z1 = body->tail.scratch.viper.sum.vz;
                has_offset = resolve_record_orientation_or_fallback(sprite->source, sprite, &body->tail.scratch.viper.sum, 0);
                if (has_offset == 0) {
                    body->tail.scratch.viper.sum.vz = 0U;
                    body->tail.scratch.viper.sum.vy = 0U;
                    body->tail.scratch.viper.sum.vx = 0U;
                }

                texture_span = 0x200020;
                light_gray = 0xC0C0C0;
                effect_coord = body->tail.scratch.viper.sum.vx + ((u16)motion->x.w.i);
                body->tail.scratch.viper.sum.vx = effect_coord;
                effect_data->x0 = effect_coord;
                effect_coord = body->tail.scratch.viper.sum.vy + ((u16)motion->y.w.i);
                body->tail.scratch.viper.sum.vy = effect_coord;
                effect_data->y0 = effect_coord;
                effect_coord = body->tail.scratch.viper.sum.vz + ((u16)motion->z.w.i);
                body->tail.scratch.viper.sum.vz = effect_coord;
                effect_data->z0 = effect_coord;
                effect_data->facing = actor->facing;
                effect_data->width = 0x10;
                effect_data->height = 0x10;
                effect_data->count = 0x10;
                /* BYTES: A copy through the byte field adds a temporary for the packed texture extents. */
                *(s32 *)&effect_data->du = texture_span;
                effect_data->color = light_gray;
                fade_steps = 6 - sprite->frame_index;
                base_gray = 0x141414;
                effect_data->color_step = (s32) ((fade_steps * 0x30303) + base_gray);
                effect_data->vertical = effect_vectors_a.item[sprite->frame_index - 3];
                effect_data->horizontal = effect_vectors_b.item[sprite->frame_index - 3];
                effect_data->tpage = GetTPage(0, 1, 0x2C0, 0x100);
                effect_data->clut = GetClut(0, 0x1F8);
            }
        }
        ticks_left = body->action_timer - 1;
        body->action_timer = ticks_left;
        if ((ticks_left << 0x10) == 0 || (sprite->flags & 0x8000)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            play_sound_if_enabled(0x808);
        }
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = viper_frame_set_3;
        select_sprite_entry(sprite, viper_frame_set_3[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        body->action_state_flags = (u16) (body->action_state_flags & 0xFFF7);
        body->action_phase = (u8) (body->action_phase + 1);
        return;
    case 4:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = viper_frame_set_3;
        select_sprite_entry(sprite, viper_frame_set_3[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        if (sprite->flags & 0x8000) {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        previous_state = body->action_phase;
        body->action_phase = (u8) (previous_state + 1);
        return;
    case 5:
        axis_distance = (s16) ((u16)motion->x.w.i);
        start_coord = body->tail.scratch.viper.origin_x;
        axis_distance = axis_distance - start_coord;
        if (axis_distance < 0) {
            axis_distance = 0 - axis_distance;
        }
        if (axis_distance < 0x41) {
            axis_distance = (s16) ((u16)motion->y.w.i);
            start_coord = body->tail.scratch.viper.origin_y;
            axis_distance = axis_distance - start_coord;
            if (axis_distance < 0) {
                axis_distance = 0 - axis_distance;
            }
            if (axis_distance >= 0x41) {
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            }
        } else {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        if ((s16) ((u16)motion->x.w.i) != body->tail.scratch.viper.origin_x) {
            return;
        }
        if ((s16) ((u16)motion->y.w.i) != body->tail.scratch.viper.origin_y) {
            return;
        }
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 0x100);
        body->unk_8C.handler = viper_action_continuation_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        actor_handle = actor->target;
        if (actor_handle == 0) {
            return;
        }
        if (actor->flags14 & 0x20000) {
            return;
        }
        roll_actor_stack_split(actor_handle, 0x10);
        return;
    }
}
