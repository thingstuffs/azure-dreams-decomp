#include "shared/item_ids.h"
#include "common.h"
#include "dungeon/monster/troll.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"




/*
 * Stops motion and selects directional attack frames for the sword (SwordId). Schedules
 * sounds, damage, and the extra effects of ITEM_BOW_GUN by tick or animation completion, then charges
 * MP, advances status timers, and releases the active actor.
 */
void advance_troll_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {

    switch (body->action_phase) {

    case TROLL_ATTACK_BEGIN:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

    /* fallthrough */
    case TROLL_ATTACK_WIND_UP:
        body->action_timer++;
        if ((body->action_timer != 4) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        switch (entity->carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            SELECT_VIEW_FRAMES(sprite, troll_slot_f_form_13_attack_direction_frames, entity->facing);
            return;
        case ITEM_HAMMER:
            SELECT_VIEW_FRAMES(sprite, troll_slot_f_form_14_attack_direction_frames, entity->facing);
            return;
        case ITEM_BOW_GUN:
            SELECT_VIEW_FRAMES(sprite, troll_slot_f_ranged_form_attack_direction_frames, entity->facing);
            body->action_phase = TROLL_ATTACK_SHOOT;
            play_sound_if_enabled(0x60C);
            return;
        default:
            return;
        }

    case TROLL_ATTACK_STRIKE:
        body->action_timer++;
        if ((body->action_timer == 5) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(entity, sprite, entity->facing, 1);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 3) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
            return;
        }
        return;

    case TROLL_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            spend_actor_mp(entity, MP_POINTS(1));
            body->action_callback.handler = update_troll_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity);
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;

    case TROLL_ATTACK_SHOOT:
        body->action_timer++;
        if ((body->action_timer == 10) || (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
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
            body->action_phase = TROLL_ATTACK_FINISH;
        }
    /* fallthrough */
    case TROLL_ATTACK_UNUSED:
    default:
        return;
    }
}
