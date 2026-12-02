#include "dungeon/effect/motion.h"
/* Relink of matched dungeon/func_80F8AA60; every changed retail word is a paired relocation. */
#define zu_timed_effect_scale_x_steps zu_slot_f_timed_effect_scale_x_steps
#define zu_timed_effect_scale_y_steps zu_slot_f_timed_effect_scale_y_steps
#define zu_object_callback D_8016E688
#define zu_timed_effect_return_direction_frames timed_visual_slot_f_return_frames
#define zu_timed_effect_wait_direction_frames timed_visual_slot_f_wait_frames
#define create_cylindrical_effect func_8016E5E0
#include "modules/dungeon_ovl_fa7000.h"
#include "dungeon/actor/timed_visual_slot_f.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
extern void func_8016B138(void *, void *, void *, void *);

#ifndef NULL
#define NULL ((void *)0)
#endif


typedef struct {
    u16 value[5];
} Record10;

#include "engine/scene.h"

/* Retail stores each five-halfword record in a word-aligned 12-byte slot.
 * Keep the local copies at ten bytes; the storage wrapper owns the two zero
 * tail bytes that genuine ASPSX does not add implicitly at section end. */
typedef struct {
    Record10 values;
} __attribute__((aligned(4))) ParameterRecord5;
extern const ParameterRecord5 zu_slot_f_timed_effect_scale_x_steps;
extern const ParameterRecord5 zu_slot_f_timed_effect_scale_y_steps;
extern u8 D_8016E688[];

/* Updates a timed effect sequence and restores the actor animation when it finishes. */
void update_actor_timed_visual(ActorRecord *state_input, ObjectPosition *motion_input, SpriteFrameState *animation_input, ActorRecord *actor_input) {
    ObjectPosition *motion = motion_input;
    GteOffset spawn_offset;
    Record10 effect_values_1c = zu_slot_f_timed_effect_scale_x_steps.values;
    Record10 effect_values_1e = zu_slot_f_timed_effect_scale_y_steps.values;
    s32 active_state = 1;
    s32 state;
    u16 animation_flags;
    s16 timer;
    ObjectNodeHeader *effect_object;
    CylindricalEffectWork *spawned_data;
    ActorRecord *effect_data;
    s32 next_state;

    state_input->unk_A0.parts.low--;
    state = state_input->action_phase;

    switch (state) {
    case 0:
        animation_flags = animation_input->flags;
        if (animation_flags & 0x8000) {
            effect_data = actor_input->target;
            if (effect_data != 0) {
                advance_eligible_actor_or_perform_action(effect_data, 0x10, 0x10);
                state_input->action_phase = 2;
            } else {
                state_input->action_phase = 2;
            }
            return;
        }

        if (!(animation_flags & 0x6000)) {
            return;
        }

        if (resolve_record_orientation_or_fallback(animation_input->source, animation_input, &spawn_offset.orientation, 0) == 0) {
            spawn_offset.distance[2] = 0;
            spawn_offset.distance[1] = 0;
            spawn_offset.distance[0] = 0;
        }

        effect_object = func_8003FD64(0x201, &scene_object_list_anchor.next);
        if (effect_object != NULL) {
            func_8004491C(effect_object, D_8016E688);
            effect_object->update_callback = func_8016E5E0;
            spawned_data = (CylindricalEffectWork *)(effect_object + 1);
            spawned_data->origin_x = (u16)motion->x.w.i + spawn_offset.distance[0];
            spawned_data->origin_y = (u16)motion->y.w.i + spawn_offset.distance[1];
            spawned_data->origin_z = (u16)motion->z.w.i + spawn_offset.distance[2];
            spawned_data->shade = 0x80;
            spawned_data->timer = active_state;
        }
        play_sound_if_enabled(0x815);
        {

            next_state = state_input->action_phase;
            state = 0x1E;
            state_input->action_timer = state;
        }
        state_input->action_phase = next_state + 1;
        return;
    case 1:
        effect_data = actor_input->target;
        if (effect_data != 0) {
            timer = (state_input->action_timer);
            if (timer >= 0x12) {
                effect_object = (ObjectNodeHeader *)((u8 *)(long)effect_data - 0x20);
                if (timer < 0x17) {
                    effect_object->sprite->scale_x = effect_values_1c.value[timer - 0x12];
                    effect_object->sprite->scale_y = effect_values_1e.value[(state_input->action_timer)
                        - 0x12];
                }
            }
        }

        if ((state_input->action_timer) == 0x14) {
            effect_data = actor_input->target;
            if (effect_data != 0) {
                advance_eligible_actor_or_perform_action(effect_data, 0x10, 0x10);
            }
        }

        timer = state_input->action_timer - 1;
        state_input->action_timer = timer;
        if (timer > 0) {
            return;
        }

        animation_input->frameTable = timed_visual_slot_f_wait_frames;
        func_80047784(animation_input,
            timed_visual_slot_f_wait_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_input->facing + 0x100) >> 9) & 7],
            0);
        next_state = state_input->action_phase;
        state_input->action_phase = next_state + 1;
        return;
    case 2:
        if (animation_input->flags & 0xE000) {

            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            spend_actor_mp(actor_input, 0x800);
            animation_input->frameTable = timed_visual_slot_f_return_frames;
            func_80047784(animation_input,
                timed_visual_slot_f_return_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_input->facing + 0x100) >> 9) & 7],
                0);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            advance_status_timers(actor_input);
            actor_input->pending_turn_updates = 0;
            actor_input->action_flags &= 0x7FFF;
            state_input->unk_8C.address = func_8016B138;
        }
        break;
    }
}

