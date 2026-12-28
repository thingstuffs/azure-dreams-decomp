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
#include "shared/actor_property_flags.h"

/* ActorRecord.action_phase of the attack. */
enum ViperAttackPhase {
    VIPER_ATTACK_BEGIN = 0, /* keep the start point; off screen do the damage at once and go to RETURN */
    VIPER_ATTACK_STEP_BACK = 1, /* step back until the frames end */
    VIPER_ATTACK_LEAP = 2, /* leap up, still moving back; at the end of the frames turn the motion forward */
    VIPER_ATTACK_STRIKE = 3, /* draw the trail and do the damage after seven ticks, off screen at once */
    VIPER_ATTACK_RECOVER = 4, /* wait for the end of the frames */
    VIPER_ATTACK_RETURN = 5, /* return to the start, spend MP, give control back; the target may lose attack */
};

/* Updates a staged movement animation, emits effects, and restores the actor at its starting position. */
/* Animates Viper's backward leap and forward strike, draws its attack trail, then returns, spends MP, and
 * may lower the attack of the target by one. */
void update_viper_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    ViperTrailWave effect_vectors_a[3] = { { 0, 2048, 128 }, { 32, 2048, 128 }, { 0, 2048, 128 } };
    ViperTrailWave effect_vectors_b[3] = { { 32, 2048, 64 }, { 0, 2048, 128 }, { 16, 0, 128 } };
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
    ViperTrailBody *effect_data;
    ObjectNodeHeader *effect;

    switch (body->action_phase) {
    default:
        return;
    case VIPER_ATTACK_BEGIN:
        body->tail.scratch.viper.origin_x = motion->x.w.i;
        body->tail.scratch.viper.origin_y = motion->y.w.i;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = VIPER_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            return;
        }
        facing = FACING_DIRECTION(actor->creature.facing);
        reverse_facing = facing + 4;
        wrapped_facing = reverse_facing;
        if (reverse_facing < 0) {
            wrapped_facing = facing + 0xB;
        }
        direction_index = reverse_facing - (wrapped_facing & 0x18);
        motion->velocity_x.v = (dir_step_x[direction_index] * 0x30000);
        motion->velocity_y.v = (dir_step_y[direction_index] * 0x30000);
        SELECT_VIEW_FRAMES(sprite, viper_staged_backstep_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case VIPER_ATTACK_STEP_BACK:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_staged_leap_frames, actor->creature.facing);
        body->height_offset.value = 0;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion->velocity_z.v = WORLD_UNITS(-12);
        body->action_phase++;
        return;
    case VIPER_ATTACK_LEAP:
        vertical_speed = motion->velocity_z.v + 0x20000;
        motion->velocity_z.v = vertical_speed;
        body->height_offset.value += vertical_speed;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = (0 - motion->velocity_x.v) >> 1;
        motion->velocity_y.v = (0 - motion->velocity_y.v) >> 1;
        SELECT_VIEW_FRAMES(sprite, viper_frame_set_4, actor->creature.facing);
        body->action_timer = 7;
        body->action_phase++;
        return;
    case VIPER_ATTACK_STRIKE:
        if (sprite->frame_index < 3) {
            if (get_sprite_attachment_offset(sprite->source, sprite, &body->tail.scratch.viper.attach_position, 0) == 0) {
                body->tail.scratch.viper.attach_position.vx = body->tail.scratch.viper.attach_position.vy =
                    body->tail.scratch.viper.attach_position.vz = 0;
            }
            body->tail.scratch.viper.attach_position.vx += motion->x.w.i;
            body->tail.scratch.viper.attach_position.vy += motion->y.w.i;
            body->tail.scratch.viper.attach_position.vz += motion->z.w.i;
        } else {
            effect = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                s32 texture_span;
                s32 light_gray;
                s32 base_gray;

                effect->update_callback = &fade_and_expire_viper_trail;
                register_node(effect, &draw_fading_linked_quads);
                effect_data = NODE_BODY(effect);
                effect_data->x1 = body->tail.scratch.viper.attach_position.vx;
                effect_data->y1 = body->tail.scratch.viper.attach_position.vy;
                effect_data->z1 = body->tail.scratch.viper.attach_position.vz;
                has_offset = get_sprite_attachment_offset(sprite->source, sprite, &body->tail.scratch.viper.attach_position, 0);
                if (has_offset == 0) {
                    body->tail.scratch.viper.attach_position.vx = body->tail.scratch.viper.attach_position.vy =
                        body->tail.scratch.viper.attach_position.vz = 0;
                }

                texture_span = 0x200020;
                light_gray = 0xC0C0C0;
                effect_coord = body->tail.scratch.viper.attach_position.vx + motion->x.w.i;
                body->tail.scratch.viper.attach_position.vx = effect_coord;
                effect_data->x0 = effect_coord;
                effect_coord = body->tail.scratch.viper.attach_position.vy + motion->y.w.i;
                body->tail.scratch.viper.attach_position.vy = effect_coord;
                effect_data->y0 = effect_coord;
                effect_coord = body->tail.scratch.viper.attach_position.vz + motion->z.w.i;
                body->tail.scratch.viper.attach_position.vz = effect_coord;
                effect_data->z0 = effect_coord;
                effect_data->facing = actor->creature.facing;
                effect_data->width = 0x10;
                effect_data->height = 0x10;
                effect_data->segment_count = 0x10;
                /* BYTES: A copy through the byte field adds a temporary for the packed texture extents. */
                *(s32 *)&effect_data->du = texture_span;
                effect_data->color = light_gray;
                fade_steps = 6 - sprite->frame_index;
                base_gray = 0x141414;
                effect_data->color_step = (fade_steps * 0x30303) + base_gray;
                effect_data->vertical = effect_vectors_a[sprite->frame_index - 3];
                effect_data->horizontal = effect_vectors_b[sprite->frame_index - 3];
                effect_data->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
                effect_data->clut = GetClut(0, 0x1F8);
            }
        }
        body->action_timer--;
        if (body->action_timer == 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, 1);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_frame_set_3, actor->creature.facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;
    case VIPER_ATTACK_RECOVER:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_frame_set_3, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        body->action_phase++;
        return;
    case VIPER_ATTACK_RETURN:
        axis_distance = motion->x.w.i;
        start_coord = body->tail.scratch.viper.origin_x;
        axis_distance -= start_coord;
        if (axis_distance < 0) {
            axis_distance = 0 - axis_distance;
        }
        if (axis_distance < 0x41) {
            axis_distance = motion->y.w.i;
            start_coord = body->tail.scratch.viper.origin_y;
            axis_distance -= start_coord;
            if (axis_distance < 0) {
                axis_distance = 0 - axis_distance;
            }
            if (axis_distance >= 0x41) {
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            }
        } else {
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        }
        if (motion->x.w.i != body->tail.scratch.viper.origin_x) {
            return;
        }
        if (motion->y.w.i != body->tail.scratch.viper.origin_y) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_monster_actions_with_special;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        actor_handle = actor->creature.target;
        if (actor_handle == 0) {
            return;
        }
        if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
            return;
        }
        roll_actor_attack_loss(actor_handle, 0x10);
        return;
    }
}
