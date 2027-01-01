#include "dungeon/monster/weadog_frames.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/monster/weadog.h"

#include "shared/gpu_packets.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"

/* ActorRecord.action_phase of the attack with a projectile. */
enum WeadogThrowPhase {
    WEADOG_THROW_WIND_UP = 0, /* wait twenty ticks, then set the frames; off screen go on at once */
    WEADOG_THROW_THROW = 1, /* create the projectile */
    WEADOG_THROW_PLAY_OUT = 2, /* hold a frame, then wait for the end of the frames */
    WEADOG_THROW_WAIT_LANDING = 3, /* wait until the projectile lands and clears its mark, spend MP, give control back */
};

/* Weadog throws a projectile in an arc. After switching back to idle frames, wait until the projectile
 * is no longer marked in flight, then charge a base cost of 32 MP and resume the turn handler. */
void update_weadog_projectile_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                     ActorRecord *actor) {
    SignedPair16 direction_vectors[DIRECTION_COUNT];
    s32 state;
    u8 *animations;
    s32 direction_index;
    ObjectNodeHeader *projectile_node;
    SpriteFrameState *spawned_sprite;
    WeadogFlightBody *spawned_work;
    ObjectPosition *spawned_pos;
    u8 *facing_frames;

    __builtin_memcpy(direction_vectors, weadog_slot_g_direction_steps, sizeof(direction_vectors));
    state = body->action_phase;
    switch (state) {
    case WEADOG_THROW_WIND_UP:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer++;
        if ((body->action_timer < 20) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        animations = weadog_projectile_attack_direction_frames;
        SELECT_VIEW_FRAMES(sprite, animations, actor->creature.facing);
        body->action_timer = 20;
        body->action_phase++;
    /* fallthrough */
    case WEADOG_THROW_THROW:
        if ((body->action_timer == 19) || (sprite->flags & SPRITE_OFFSCREEN)) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                play_sound_if_enabled(AUDIO_ATTACK_LAUNCH);
            }
            projectile_node = alloc_flagged_object_node(NODE_WITH_SPRITE);
            if (projectile_node != NULL) {
                projectile_node->update_callback = weadog_object_callback;
                spawned_work = NODE_BODY(projectile_node);
                register_node(projectile_node, project_sprite_chain);
                spawned_sprite = projectile_node->sprite;
                spawned_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                spawned_work->owner = body;
                spawned_pos = projectile_node->position;
                spawned_pos->x.w.i = position->x.w.i;
                spawned_pos->y.w.i = position->y.w.i;
                spawned_pos->z.w.i = position->z.w.i - 32;
                spawned_work->velocity_x = direction_vectors[FACING_DIRECTION(actor->creature.facing)].x << 19;
                spawned_work->velocity_y = direction_vectors[FACING_DIRECTION(actor->creature.facing)].y << 19;
                spawned_work->velocity_z = -0xE0000;
                spawned_work->gravity = 0x14900;
                spawned_work->direction = FACING_DIRECTION(actor->creature.facing);
                spawned_sprite = projectile_node->sprite;
                spawned_sprite->scale_x = spawned_sprite->scale_y = ONE;
                spawned_sprite->depth_bias = direction_vectors[FACING_DIRECTION(actor->creature.facing)].y * 6;
                body->action_data.halves.low = WEADOG_THROW_IN_FLIGHT;
                spawned_work->tile_x = position->x.w.i / TILE_SIZE;
                spawned_work->tile_y = position->y.w.i / TILE_SIZE;
                spawned_sprite->color.c.r = spawned_sprite->color.c.g = spawned_sprite->color.c.b =
                    COLOR_NEUTRAL_LEVEL;
                spawned_sprite->source = weadog_projectile_sprite_source;
            }
        }
        if ((body->action_timer == 18) || (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        body->action_timer--;
        if ((body->action_timer <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            return;
        }
        return;
    case WEADOG_THROW_PLAY_OUT:
        if (((sprite->frame_index == state) && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 35;
        }
        body->action_timer--;
        if ((body->action_timer <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == weadog_idle_direction_frames) {
            return;
        }
        sprite->frameTable = weadog_idle_direction_frames;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        direction_index = VIEW_DIRECTION(actor->creature.facing);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction_index], 0);
        body->action_phase++;
        return;
    case WEADOG_THROW_WAIT_LANDING:
        if (body->action_data.halves.low != WEADOG_THROW_IN_FLIGHT) {
            spend_actor_mp(actor, MP_POINTS(32));
            body->action_callback.handler = dispatch_monster_actions_with_special;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    }
}
