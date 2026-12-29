#include "shared/item_ids.h"
#include "dungeon/monster/troll/advance_actor_timed_tile_motion.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/troll.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Applies Troll's pending HP change; at 0 HP starts the defeat with the frames of its weapon, otherwise plays the
 * recoil, returns Troll to its tile and hands back to its behavior. */
void update_troll_recoil(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 weapon_subtype;
    s16 timer;
    s16 old_timer;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(actor);
        body->action_timer = 6;
        body->action_phase++;
        if (actor->creature.hp == 0) {
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            weapon_subtype = actor->creature.carried_item.subtype;
            switch (weapon_subtype) {
            case ITEM_TROLL_SWORD:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_sword_hurt_direction_frames);
                break;
            case ITEM_HAMMER:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_hammer_hurt_direction_frames);
                break;
            case ITEM_BOW_GUN:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_bow_gun_hurt_direction_frames);
                break;
            }
        } else {
            if ((sprite->flags & SPRITE_OFFSCREEN) == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        }
        break;
    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer = --body->action_timer;
        if (timer > 0) {
            transform->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
            transform->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
        } else if (timer == 0) {
            transform->velocity_x.v =
                dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
            transform->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 18;
            body->action_timer = 12;
            body->action_phase++;
        }
        break;
    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->creature.hp == 0) {
            transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
            weapon_subtype = actor->creature.carried_item.subtype;
            switch (weapon_subtype) {
            case ITEM_TROLL_SWORD:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_sword_hurt_direction_frames);
                break;
            case ITEM_HAMMER:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_hammer_hurt_direction_frames);
                break;
            case ITEM_BOW_GUN:
                begin_actor_defeat_with_frames(body, transform, sprite, troll_bow_gun_hurt_direction_frames);
                break;
            }
        } else {
            timer = body->action_timer;
            if (timer != 0) {
                s32 velocity_x = (distance_to_tile_center(sprite->tile_x, transform->x.w.i) << 16) / timer;
                s32 current_y = transform->y.w.i;

                transform->velocity_x.v = velocity_x;
                transform->velocity_y.v = (distance_to_tile_center(sprite->tile_y, current_y) << 16) / body->action_timer;
            }

            old_timer = body->action_timer--;
            if (old_timer <= 0) {
                transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
                body->action_phase++;
            }
        }
        break;
    case ACTOR_RECOIL_RETURN_SETTLE:
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = update_troll_behavior;
        break;
    }
}
