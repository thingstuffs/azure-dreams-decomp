#include "dungeon/effect/motion.h"
/* A second copy of other code. Only the symbols it refers to differ. */
#define zu_bark_scale_x_steps zu_slot_f_timed_effect_scale_x_steps
#define zu_bark_scale_y_steps zu_slot_f_timed_effect_scale_y_steps
#define zu_object_callback draw_linked_gradient_quads
#define zu_bark_return_direction_frames timed_visual_slot_f_return_frames
#define zu_bark_wait_direction_frames timed_visual_slot_f_wait_frames
#define create_cylindrical_effect func_8016E5E0
#include "modules/dungeon_ovl_fa7000.h"
#include "dungeon/actor/timed_visual_slot_f.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"



#include "dungeon/actor/timed_visual_scale_steps.h"

#include "engine/scene.h"
#include "shared/actor_action_flags.h"

s32 draw_linked_gradient_quads(CylindricalEffectWork *body, ObjectPosition *position, SpriteFrameState *sprite);

/* Updates a timed effect sequence and restores the actor animation when it finishes. */
void update_actor_timed_visual(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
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

    body->action_work.parts.ticks--;
    state = body->action_phase;

    switch (state) {
    case 0:
        animation_flags = sprite->flags;
        if (animation_flags & SPRITE_OFFSCREEN) {
            effect_data = actor->target;
            if (effect_data != 0) {
                advance_eligible_actor_or_perform_action(effect_data, 0x10, 0x10);
                body->action_phase = 2;
            } else {
                body->action_phase = 2;
            }
            return;
        }

        if (!(animation_flags & SPRITE_ANIM_DONE)) {
            return;
        }

        if (resolve_record_orientation_or_fallback(sprite->source, sprite, &spawn_offset.orientation, 0) == 0) {
            spawn_offset.distance[0] = spawn_offset.distance[1] = spawn_offset.distance[2] = 0;
        }

        effect_object = allocate_list_node(0x201, &scene_object_list_anchor.next);
        if (effect_object != NULL) {
            func_8004491C(effect_object, draw_linked_gradient_quads);
            effect_object->update_callback = func_8016E5E0;
            spawned_data = NODE_BODY(effect_object);
            spawned_data->origin.vx = motion->x.w.i + spawn_offset.distance[0];
            spawned_data->origin.vy = motion->y.w.i + spawn_offset.distance[1];
            spawned_data->origin.vz = motion->z.w.i + spawn_offset.distance[2];
            spawned_data->shade = 0x80;
            spawned_data->timer = active_state;
        }
        play_sound_if_enabled(0x815);

        state = 0x1E;
        body->action_timer = state; body->action_phase++;
        return;
    case 1:
        effect_data = actor->target;
        if (effect_data != 0) {
            timer = body->action_timer;
            if (timer >= 0x12) {
                effect_object = NODE_HEADER(effect_data);
                if (timer < 0x17) {
                    effect_object->sprite->scale_x = effect_values_1c.value[timer - 0x12];
                    effect_object->sprite->scale_y = effect_values_1e.value[body->action_timer
                        - 0x12];
                }
            }
        }

        if (body->action_timer == 0x14) {
            effect_data = actor->target;
            if (effect_data != 0) {
                advance_eligible_actor_or_perform_action(effect_data, 0x10, 0x10);
            }
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        sprite->frameTable = timed_visual_slot_f_wait_frames;
        select_sprite_entry(sprite,
            timed_visual_slot_f_wait_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_phase++;
        return;
    case 2:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            motion->velocity_x.v = motion->velocity_y.v = 0;
            spend_actor_mp(actor, MP_POINTS(8));
            sprite->frameTable = timed_visual_slot_f_return_frames;
            select_sprite_entry(sprite,
                timed_visual_slot_f_return_frames[VIEW_DIRECTION(actor->facing)],
                0);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            advance_status_timers(actor);
            actor->pending_turn_updates = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.address = update_zu_behavior;
        }
        break;
    }
}

