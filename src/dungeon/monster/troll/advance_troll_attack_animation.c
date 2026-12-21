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
 * Stops motion and selects directional attack frames for action codes 13, 14, or 15. Schedules
 * sounds, damage, and the extra action-15 effects by tick or animation completion, then charges
 * MP, advances status timers, and releases the active actor.
 */
void advance_troll_attack_animation(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 timer;
    u8 state;

    state = action->action_phase;
    switch (state) {

    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->action_timer = 0;
        action->action_phase++;
        if (!(sprite->flags & 0x8000)) {
            return;
        }

    case 1:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if ((timer != 4) && !(sprite->flags & 0x8000)) {
            return;
        }
        action->action_timer = 0;
        action->action_phase++;
        switch (entity->carried_item.subtype) {
        case 13:
            sprite->frameTable = troll_slot_f_form_13_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_form_13_attack_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
            return;
        case 14:
            sprite->frameTable = troll_slot_f_form_14_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_form_14_attack_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
            return;
        case 15:
            sprite->frameTable = troll_slot_f_ranged_form_attack_direction_frames;
            select_sprite_entry(sprite,
                troll_slot_f_ranged_form_attack_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7],
                0);
            action->action_phase = 5;
            play_sound_if_enabled(0x60C);
            return;
        default:
            return;
        }

    case 2:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if ((timer == 5) || (sprite->flags & 0x8000)) {
            resolve_attack_damage_and_effects(entity, sprite, entity->facing, 1);
            action->action_timer = 0;
            action->action_phase++;
        }
        if (action->action_timer == 3) {
            play_sound_if_enabled(0x804);
            return;
        }
        return;

    case 3:
        if (sprite->flags & 0xE000) {
            spend_actor_mp(entity, 0x100);
            action->unk_8C.handler = update_troll_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity);
            entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;

    case 5:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if ((timer == 10) || (sprite->flags & 0x8000)) {
            sprite->flags |= 0x0800;
            play_sound_if_enabled(0x804);
            create_targeted_motion_effect(action, motion, sprite, entity);
            create_actor_action_effect(action, motion, sprite, entity);
        }
        if ((action->action_timer == 12) ||
            (sprite->flags & 0x8000)) {
            resolve_attack_damage_and_effects(entity, sprite, entity->facing,
                action->tail.scratch.troll.travel_steps);
        }
        if ((action->action_timer == 20) ||
            (sprite->flags & 0x8000)) {
            sprite->flags &= 0xF7FF;
            action->action_timer = 0;
            action->action_phase = 3;
        }
    case 4:
    default:
        return;
    }
}
