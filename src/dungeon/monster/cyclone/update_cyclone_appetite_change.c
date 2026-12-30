#include "shared/actor_property_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/cyclone.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/system.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_action_flags.h"

/* Runs Cyclone's appetite spell: a familiar Cyclone cures the target's anorexia, any other tries to inflict it; then
 * spends 4 MP and returns to dispatch. */
void update_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    u16 sprite_flags;
    u16 timer;
    ActorRecord *target;

    switch (body->action_phase) {
    case CYCLONE_EFFECT_CREATE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                target = actor->creature.target;
                if (clear_anorexia_if_present(target)) {
                    show_entity_message_second_copy(1, actor->creature.target);
                } else {
                    show_entity_message_second_copy(0, actor->creature.target);
                }
            } else {
                target = actor->creature.target;
                if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    if (try_inflict_anorexia(target)) {
                        show_anorexia_result_message(1, actor->creature.target);
                    } else {
                        show_anorexia_result_message(0, actor->creature.target);
                    }
                } else {
                    try_inflict_anorexia(target);
                }
            }
            body->action_phase = CYCLONE_EFFECT_FINISH;
            return;
        }

        if ((sprite->frame_index != 1 || !(sprite_flags & SPRITE_ANIM_STEPPED)) &&
            !(sprite_flags & SPRITE_ANIM_DONE)) {
            break;
        }

        create_cyclone_sprite_traveling_to_target(body, position, sprite);
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            show_entity_message(1, actor);
        } else if (actor->creature.target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            show_entity_message(0, actor);
        }
        play_sound_if_enabled(AUDIO_CYCLONE_APPETITE);
        timer = 32;
        body->action_timer = timer;
        body->action_phase++;
        break;

    case CYCLONE_EFFECT_WAIT:
        body->action_timer--;
        if (body->action_timer == 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                target = actor->creature.target;
                if (clear_anorexia_if_present(target)) {
                    show_entity_message_second_copy(1, actor->creature.target);
                } else {
                    show_entity_message_second_copy(0, actor->creature.target);
                }
            } else {
                target = actor->creature.target;
                if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    if (try_inflict_anorexia(target)) {
                        show_anorexia_result_message(1, actor->creature.target);
                    } else {
                        show_anorexia_result_message(0, actor->creature.target);
                    }
                } else {
                    try_inflict_anorexia(target);
                }
            }
            body->action_timer = 4;
            body->action_phase++;
        }
        break;

    case CYCLONE_EFFECT_FINISH:
        body->action_timer--;
        if (body->action_timer == 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            spend_actor_mp(actor, MP_POINTS(4));
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_callback.handler = update_cyclone_turn;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        break;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        s32 direction;

        sprite->frameTable = cyclone_move_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, cyclone_move_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
    }
}
