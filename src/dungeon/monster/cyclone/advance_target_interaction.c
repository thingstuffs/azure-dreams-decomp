#include "shared/actor_property_flags.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/cyclone.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/system.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/actor_action_flags.h"

/* Advances the timed target interaction and updates the directional animation. */
void advance_target_interaction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 sprite_flags;
    u16 timer;
    ActorRecord *target;

    switch (body->action_phase) {
    case CYCLONE_EFFECT_CREATE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            sprite->flags = sprite_flags | SPRITE_ANIM_DONE;
            if (actor->flags14 & ACTOR_PARTY_MEMBER) {
                target = actor->target;
                if (clear_anorexia_if_present(target)) {
                    func_801763CC(1, actor->target);
                } else {
                    func_801763CC(0, actor->target);
                }
            } else {
                target = actor->target;
                if (target->flags14 & ACTOR_PARTY_MEMBER) {
                    if (request_random_slot_effect(target)) {
                        show_entity_message_with_prefix(1, actor->target);
                    } else {
                        show_entity_message_with_prefix(0, actor->target);
                    }
                } else {
                    request_random_slot_effect(target);
                }
            }
            body->action_phase = CYCLONE_EFFECT_FINISH;
            return;
        }

        if (sprite->frame_index == 1) {
            if (!(sprite_flags & SPRITE_ANIM_STEPPED)) {
                if (!(sprite_flags & SPRITE_ANIM_DONE)) {
                    break;
                }
            }
        } else if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            break;
        }

        create_source_to_owner_sprite(body, position, sprite);
        if (actor->flags14 & ACTOR_PARTY_MEMBER) {
            show_entity_message(1, actor);
        } else if (actor->target->flags14 & ACTOR_PARTY_MEMBER) {
            show_entity_message(0, actor);
        }
        play_sound_if_enabled(0x708);
        timer = 0x20;
        body->action_timer = timer;
        body->action_phase++;
        break;

    case CYCLONE_EFFECT_WAIT:
        body->action_timer--;
        if (body->action_timer == 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
            if (actor->flags14 & ACTOR_PARTY_MEMBER) {
                target = actor->target;
                if (clear_anorexia_if_present(target)) {
                    func_801763CC(1, actor->target);
                } else {
                    func_801763CC(0, actor->target);
                }
            } else {
                target = actor->target;
                if (target->flags14 & ACTOR_PARTY_MEMBER) {
                    if (request_random_slot_effect(target)) {
                        show_entity_message_with_prefix(1, actor->target);
                    } else {
                        show_entity_message_with_prefix(0, actor->target);
                    }
                } else {
                    request_random_slot_effect(target);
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
            body->action_callback.handler = dispatch_cyclone_actions;
            g_dungeon_status.active_actor = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        break;
    }

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        s32 direction;

        sprite->frameTable = cyclone_move_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9;
        select_sprite_entry(sprite, cyclone_move_direction_frames[direction & 7], 0);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
    }
}
