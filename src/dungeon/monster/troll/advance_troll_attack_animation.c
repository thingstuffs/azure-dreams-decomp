#include "common.h"
#include "dungeon/monster/troll.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"




/*
 * Stops motion and selects directional attack frames for the sword (enum TrollSword). Schedules
 * sounds, damage, and the extra effects of TROLL_SWORD_SECOND by tick or animation completion, then charges
 * MP, advances status timers, and releases the active actor.
 */
void advance_troll_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {

    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

    /* fallthrough */
    case 1:
        body->action_timer++;
        if (((s16)body->action_timer != 4) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        switch (entity->carried_item.subtype) {
        case TROLL_SWORD_THIRD:
            sprite->frameTable = troll_slot_f_form_13_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_form_13_attack_direction_frames[VIEW_DIRECTION(entity->facing)],
                0);
            return;
        case TROLL_SWORD_FIRST:
            sprite->frameTable = troll_slot_f_form_14_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_form_14_attack_direction_frames[VIEW_DIRECTION(entity->facing)],
                0);
            return;
        case TROLL_SWORD_SECOND:
            sprite->frameTable = troll_slot_f_ranged_form_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_ranged_form_attack_direction_frames[VIEW_DIRECTION(entity->facing)],
                0);
            body->action_phase = 5;
            play_sound_if_enabled(0x60C);
            return;
        default:
            return;
        }

    case 2:
        body->action_timer++;
        if (((s16)body->action_timer == 5) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(entity, sprite, entity->facing, 1);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 3) {
            play_sound_if_enabled(0x804);
            return;
        }
        return;

    case 3:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(entity, 0x100);
            body->action_callback.handler = update_troll_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity);
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;

    case 5:
        body->action_timer++;
        if (((s16)body->action_timer == 10) || (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(0x804);
            create_targeted_motion_effect(body, motion, sprite, entity);
            create_actor_action_effect(body, motion, sprite, entity);
        }
        if ((body->action_timer == 12) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(entity, sprite, entity->facing,
                body->tail.scratch.troll.travel_steps);
        }
        if ((body->action_timer == 20) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_timer = 0;
            body->action_phase = 3;
        }
    /* fallthrough */
    case 4:
    default:
        return;
    }
}
