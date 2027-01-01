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
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/viper/attack_trail.h"
#include "shared/actor_property_flags.h"
#include "sdk/abs.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/effect.h"

#define VIPER_TRAIL_FRAME_COUNT 3

/* ActorRecord.action_phase of the attack. */
enum ViperAttackPhase {
    VIPER_ATTACK_BEGIN = 0, /* keep the start point; off screen do the damage at once and go to RETURN */
    VIPER_ATTACK_STEP_BACK = 1, /* step back until the frames end */
    VIPER_ATTACK_LEAP = 2, /* leap up, still moving back; at the end of the frames turn the motion forward */
    VIPER_ATTACK_STRIKE = 3, /* draw the trail and do the damage after seven ticks, off screen at once */
    VIPER_ATTACK_RECOVER = 4, /* wait for the end of the frames */
    VIPER_ATTACK_RETURN = 5, /* return to the start, spend MP, give control back; the target may lose attack */
};

/* Chance argument to roll_actor_attack_loss after Viper’s strike. */
#define VIPER_ATTACK_LOSS_CHANCE 0x10 /* A luck roll below this lowers an unprotected target's attack by one if the attack is at least 2. */

/* ViperTrailBody.segment_count sets the strike trail subdivision count. */
#define VIPER_TRAIL_SEGMENTS 0x10 /* Divide the trail between consecutive attachments into this many intervals */

/* First sprite frame that indexes the two Viper attack trail vector tables. */
/* Begin drawing the trail from the previous attachment and use the first pair of vectors */
#define VIPER_TRAIL_FIRST_FRAME 3

/* Animates Viper's backward leap and forward strike, draws its attack trail, then returns, spends MP, and
 * may lower the attack of the target by one. */
void update_viper_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ViperTrailWave vertical_waves[VIPER_TRAIL_FRAME_COUNT] = { { 0, ANGLE_HALF_TURN, 128 }, { 32, ANGLE_HALF_TURN, 128 }, { 0, ANGLE_HALF_TURN, 128 } };
    ViperTrailWave horizontal_waves[VIPER_TRAIL_FRAME_COUNT] = { { 32, ANGLE_HALF_TURN, 64 }, { 0, ANGLE_HALF_TURN, 128 }, { 16, 0, 128 } };
    s32 reverse_facing;
    ActorRecord *target;
    s32 facing;
    s32 direction_index;
    s32 vertical_speed;
    u32 fade_weight;
    u16 effect_coord;

    switch (body->action_phase) {
    default:
        return;
    case VIPER_ATTACK_BEGIN:
        body->tail.scratch.viper.origin_x = position->x.w.i;
        body->tail.scratch.viper.origin_y = position->y.w.i;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = VIPER_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        facing = FACING_DIRECTION(actor->creature.facing);
        reverse_facing = facing + DIRECTION_COUNT / 2;
        direction_index = reverse_facing % DIRECTION_COUNT;
        position->velocity_x.v = (dir_step_x[direction_index] * WORLD_UNITS(3));
        position->velocity_y.v = (dir_step_y[direction_index] * WORLD_UNITS(3));
        SELECT_VIEW_FRAMES(sprite, viper_staged_backstep_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case VIPER_ATTACK_STEP_BACK:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_staged_leap_frames, actor->creature.facing);
        body->height_offset.v = 0;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        position->velocity_z.v = WORLD_UNITS(-12);
        body->action_phase++;
        return;
    case VIPER_ATTACK_LEAP:
        vertical_speed = position->velocity_z.v + WORLD_UNITS(2);
        position->velocity_z.v = vertical_speed;
        body->height_offset.v += vertical_speed;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = (0 - position->velocity_x.v) >> 1;
        position->velocity_y.v = (0 - position->velocity_y.v) >> 1;
        SELECT_VIEW_FRAMES(sprite, viper_attack_strike_direction_frames, actor->creature.facing);
        body->action_timer = 7;
        body->action_phase++;
        return;
    case VIPER_ATTACK_STRIKE:
        if (sprite->frame_index < VIPER_TRAIL_FIRST_FRAME) {
            if (get_sprite_attachment_offset(sprite->source, sprite, &body->tail.scratch.viper.attach_position, 0) ==
                NULL) {
                body->tail.scratch.viper.attach_position.vx = body->tail.scratch.viper.attach_position.vy =
                    body->tail.scratch.viper.attach_position.vz = 0;
            }
            body->tail.scratch.viper.attach_position.vx += position->x.w.i;
            body->tail.scratch.viper.attach_position.vy += position->y.w.i;
            body->tail.scratch.viper.attach_position.vz += position->z.w.i;
        } else {
            ObjectNodeHeader *effect = alloc_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);

            if (effect != NULL) {
                ViperTrailBody *trail = NODE_BODY(effect);

                effect->update_callback = &fade_and_expire_viper_trail;
                register_node(effect, &draw_fading_linked_quads);
                trail->endpoints[1].vx = body->tail.scratch.viper.attach_position.vx;
                trail->endpoints[1].vy = body->tail.scratch.viper.attach_position.vy;
                trail->endpoints[1].vz = body->tail.scratch.viper.attach_position.vz;
                if (get_sprite_attachment_offset(sprite->source, sprite,
                                                 &body->tail.scratch.viper.attach_position, 0) == NULL) {
                    body->tail.scratch.viper.attach_position.vx = body->tail.scratch.viper.attach_position.vy =
                        body->tail.scratch.viper.attach_position.vz = 0;
                }

                effect_coord = body->tail.scratch.viper.attach_position.vx + position->x.w.i;
                body->tail.scratch.viper.attach_position.vx = effect_coord;
                trail->endpoints[0].vx = effect_coord;
                effect_coord = body->tail.scratch.viper.attach_position.vy + position->y.w.i;
                body->tail.scratch.viper.attach_position.vy = effect_coord;
                trail->endpoints[0].vy = effect_coord;
                effect_coord = body->tail.scratch.viper.attach_position.vz + position->z.w.i;
                body->tail.scratch.viper.attach_position.vz = effect_coord;
                trail->endpoints[0].vz = effect_coord;
                trail->facing = actor->creature.facing;
                trail->width = 16;
                trail->height = 16;
                trail->segment_count = VIPER_TRAIL_SEGMENTS;
                trail->texture.words[1] = RECT_WORD(32, 32);
                trail->color = COLOR_BRIGHT_GRAY;
                fade_weight = 6 - sprite->frame_index;
                trail->color_step = fade_weight * 0x30303 + 0x141414;
                trail->vertical = vertical_waves[sprite->frame_index - VIPER_TRAIL_FIRST_FRAME];
                trail->horizontal = horizontal_waves[sprite->frame_index - VIPER_TRAIL_FIRST_FRAME];
                trail->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
                trail->clut = GetClut(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
            }
        }
        body->action_timer--;
        if (body->action_timer == 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_1);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_attack_recover_direction_frames, actor->creature.facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;
    case VIPER_ATTACK_RECOVER:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, viper_attack_recover_direction_frames, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        }
        body->action_phase++;
        return;
    case VIPER_ATTACK_RETURN:
        if (abs(position->x.w.i - body->tail.scratch.viper.origin_x) > TILE_SIZE ||
            abs(position->y.w.i - body->tail.scratch.viper.origin_y) > TILE_SIZE) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        }
        if (position->x.w.i != body->tail.scratch.viper.origin_x) {
            return;
        }
        if (position->y.w.i != body->tail.scratch.viper.origin_y) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(1));
        body->action_callback.handler = dispatch_monster_actions_with_special;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        target = actor->creature.target;
        if (target == NULL) {
            return;
        }
        if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
            return;
        }
        roll_actor_attack_loss(target, VIPER_ATTACK_LOSS_CHANCE);
        return;
    }
}
