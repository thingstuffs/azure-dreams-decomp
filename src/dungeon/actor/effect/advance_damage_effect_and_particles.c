#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"

#include "dungeon/player/object.h"
#include "dungeon/actor/state.h"
#include "shared/object_node.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_action_flags.h"


/* Advances the actor rotation and color effect through fading and cleanup. */
void advance_damage_effect_and_particles(ActorRecord *effect, ObjectPosition *context, SpriteFrameState *record, ActorRecord *actor) {
    s16 fade_ticks_left;
    s16 restore_ticks;
    s16 restore_ticks_left;
    s16 next_duration;
    s32 green_result;
    s32 red_result;
    s32 green_step;
    s32 red_step;
    s32 fade_ticks;
    s32 phase_or_ticks;
    s32 blue_step;
    s32 rotation_done;
    u16 effect_level;
    u16 cycles_left;
    u16 flags;
    u8 fade_blue;
    s32 restore_blue;
    s32 fade_green;
    s32 restore_green;
    u8 red;
    u8 red_2;
    u8 phase;
    void *effect_base;
    s32 green;

    phase = effect->action_phase;
    switch (phase) {
    case 0:
        effect->tail.scratch.damage.fade_complete = 1;
        if (record->flags & SPRITE_OFFSCREEN) {
            resolve_attack_damage_and_effects(actor, record, actor->facing, 0);
            effect->action_phase = 4U;
            return;
        }
        effect->tail.scratch.damage.saved_facing = actor->facing;
        effect->action_phase = (u8) (effect->action_phase + 1);
    /* fallthrough */
    case 1:
        effect->action_state_flags |= 8;
        effect_level = effect->unk_A0.parts.high + 0x10;
        effect->unk_A0.parts.high = effect_level;
        if ((s16) effect_level < 0x81) {
            return;
        }
        phase_or_ticks = 0x80U;
        effect->unk_A0.parts.high = phase_or_ticks;
        phase_or_ticks = effect->action_phase;
        next_duration = 8;
        effect->action_timer = next_duration;
        effect->action_phase = (u8) (phase_or_ticks + 1);
        return;
    case 2:
        effect_base = NODE_HEADER(effect);
        effect->unk_A0.value = (s32) (effect->unk_A0.value
            - (effect->unk_A0.value / effect->action_timer));
        spawn_salam_particles(effect_base, actor->facing, effect->tail.scratch.damage.color.value);
        create_source_linked_fading_effect(effect_base, 1);
        red_2 = effect->tail.scratch.damage.color.parts.mode;
        red_step = (s32) (0xE0 - red_2) / effect->action_timer;
        fade_green = (u8)effect->tail.scratch.damage.color.parts.action_marker;
        /* BYTES: Keep the packed timer word read for the green fade division. */
        fade_ticks = *(s32 *)&effect->sprite_direction >> 16;
        green_step = (s32) (8 - fade_green) / fade_ticks;
        green_result = fade_green + green_step;
        red_result = red_2 + red_step;
        effect->tail.scratch.damage.color.parts.mode = (u8)red_result;
        fade_blue = effect->tail.scratch.damage.color.parts.effect_state;
        blue_step = (s32) (8 - fade_blue) / effect->action_timer;
        effect->tail.scratch.damage.color.parts.action_marker = (u8)green_result;
        fade_ticks_left = (u16) effect->action_timer - 1;
        effect->action_timer = fade_ticks_left;
        effect->tail.scratch.damage.color.parts.effect_state = (u8) (fade_blue + blue_step);
        if ((fade_ticks_left << 0x10) > 0) {
            return;
        }
        resolve_attack_damage_and_effects(actor, record, actor->facing, 0);
        phase_or_ticks = effect->action_phase;
        next_duration = 4;
        effect->action_timer = next_duration;

        effect->action_phase = (u8) (phase_or_ticks + 1);
        return;
    case 3:
        if (effect->tail.scratch.damage.saved_facing !=  actor->facing) {
            actor->facing = (s16) ((u16) actor->facing + 0x200);
            rotation_done = 0;
        } else {
            rotation_done = 1;
        }
        restore_ticks = effect->action_timer;
        if (restore_ticks > 0) {
            red = effect->tail.scratch.damage.color.parts.mode;
            restore_green = (u8)effect->tail.scratch.damage.color.parts.action_marker;
            restore_blue = effect->tail.scratch.damage.color.parts.effect_state;
            effect->tail.scratch.damage.color.parts.mode = (u8) (red + ((s32) (0x40 - red) / restore_ticks));
            green = restore_green + ((s32) (0x40
                - restore_green) / effect->action_timer);
            effect->tail.scratch.damage.color.parts.action_marker = (u8) green;
            effect->tail.scratch.damage.color.parts.effect_state = (u8) (restore_blue + ((s32) (0x40
                - restore_blue) / effect->action_timer));
        } else {
            effect->action_timer = 0;
        }
        phase_or_ticks = (u16) effect->action_timer;
        restore_ticks_left = phase_or_ticks - 1;
        phase_or_ticks = rotation_done;
        effect->action_timer = restore_ticks_left;
        if (phase_or_ticks == 0) {
            return;
        }
        phase_or_ticks = restore_ticks_left << 0x10;
        if (phase_or_ticks > 0) {
            return;
        }
        effect->action_state_flags = (u16) (effect->action_state_flags & 0xFFF7);
        effect->action_phase = (u8) (effect->action_phase + 1);
    /* fallthrough */
    case 4:
        effect->unk_A0.parts.high = 0U;
        set_record_integer_tile_center(context, record->tile_x, record->tile_y);
        g_dungeon_status.active_actor = 0;
        actor->action_flags = (u16) ((actor->action_flags) & ACTOR_ACTION_CLEAR_PENDING_MASK);
        advance_status_timers(actor);
        cycles_left = effect->tail.scratch.damage.cycles_left - 1;
        effect->tail.scratch.damage.cycles_left = cycles_left;
        if ((cycles_left << 0x10) <= 0 || ((GAME_STATE->log.head.flags) & 8)) {
            set_actor_action_state_eight(effect, context, record);
        } else {
            effect->unk_8C.handler = actor_motion_resume_address;
        }
        return;
    default:
        return;
    }
}
