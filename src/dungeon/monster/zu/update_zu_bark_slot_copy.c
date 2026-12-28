#include "dungeon/effect/motion.h"
/* A second copy of other code. Only the symbols it refers to differ. */
#define zu_bark_scale_x_steps zu_slot_f_timed_effect_scale_x_steps
#define zu_bark_scale_y_steps zu_slot_f_timed_effect_scale_y_steps
#define zu_object_callback draw_linked_gradient_quads
#define zu_bark_return_direction_frames timed_visual_slot_f_return_frames
#define zu_bark_wait_direction_frames timed_visual_slot_f_wait_frames
#define update_blinking_light_beam func_8016E5E0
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
#include "dungeon/monster/zu.h"


/* Updates a timed effect sequence and restores the actor animation when it finishes. */
void update_zu_bark_slot_f(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR spawn_offset;
    Record10 effect_values_1c = zu_slot_f_timed_effect_scale_x_steps.scale_steps;
    Record10 effect_values_1e = zu_slot_f_timed_effect_scale_y_steps.scale_steps;
    u16 animation_flags;
    s16 timer;
    ObjectNodeHeader *effect_object;
    CylindricalEffectWork *spawned_data;
    ActorRecord *effect_data;

    body->action_work.parts.ticks--;

    switch (body->action_phase) {
    case ZU_BARK_BEGIN:
        animation_flags = sprite->flags;
        if (animation_flags & SPRITE_OFFSCREEN) {
            effect_data = actor->creature.target;
            if (effect_data != 0) {
                apply_bark_to_actor(effect_data, 0x10, 0x10);
                body->action_phase = ZU_BARK_FINISH;
            } else {
                body->action_phase = ZU_BARK_FINISH;
            }
            return;
        }

        if (!(animation_flags & SPRITE_ANIM_DONE)) {
            return;
        }

        if (get_sprite_attachment_offset(sprite->source, sprite, &spawn_offset, 0) == 0) {
            spawn_offset.vx = spawn_offset.vy = spawn_offset.vz = 0;
        }

        effect_object = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect_object != NULL) {
            func_8004491C(effect_object, draw_linked_gradient_quads);
            effect_object->update_callback = func_8016E5E0;
            spawned_data = NODE_BODY(effect_object);
            spawned_data->origin.vx = motion->x.w.i + spawn_offset.vx;
            spawned_data->origin.vy = motion->y.w.i + spawn_offset.vy;
            spawned_data->origin.vz = motion->z.w.i + spawn_offset.vz;
            spawned_data->shade = 0x80;
            spawned_data->timer = 1;
        }
        play_sound_if_enabled(0x815);

        body->action_timer = 0x1E; body->action_phase++;
        return;
    case ZU_BARK_HOLD:
        effect_data = actor->creature.target;
        if (effect_data != 0) {
            timer = body->action_timer;
            if (timer >= 0x12) {
                effect_object = NODE_HEADER(effect_data);
                if (timer < 0x17) {
                    effect_object->sprite->scale_x = effect_values_1c.scales[timer - 0x12];
                    effect_object->sprite->scale_y = effect_values_1e.scales[body->action_timer
                        - 0x12];
                }
            }
        }

        if (body->action_timer == 0x14) {
            effect_data = actor->creature.target;
            if (effect_data != 0) {
                apply_bark_to_actor(effect_data, 0x10, 0x10);
            }
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, timed_visual_slot_f_wait_frames, actor->creature.facing);
        body->action_phase++;
        return;
    case ZU_BARK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            motion->velocity_x.v = motion->velocity_y.v = 0;
            spend_actor_mp(actor, MP_POINTS(8));
            SELECT_VIEW_FRAMES(sprite, timed_visual_slot_f_return_frames, actor->creature.facing);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_callback.handler = update_zu_behavior;
        }
        break;
    }
}

