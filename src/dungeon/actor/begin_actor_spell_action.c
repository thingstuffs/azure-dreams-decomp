#include "shared/actor_status_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/item/actor_target.h"

struct ObjectPosition;
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

struct ActorRecord;

/* Starts the actor's ability as ACTOR_STATE_SPELL when turns allow. A familiar with action code 5 or more must also
 * join the player's attack, else it loses the turn and goes on to next_state. */
void begin_actor_spell_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                              u8 *direction_table, ActorActionHandler next_state) {
    ActorRecord *object;
    s32 joins_attack;
    SpellDefinition *spell_def;
    SpellDefinition *type_table;
    u16 *action_flags;
    u16 turn_flags;
    s32 action_code;
    s32 slot_or_spell;

    object = actor;
    object->creature.movement_queue_state &= PATH_LENGTH_MASK;
    turn_flags = g_dungeon_status.flags;
    joins_attack = 0;

    if (!(turn_flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP))) {
        if ((object->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            (((s16)object->creature.action_flags & ACTOR_ACTION_CODE_MASK) >= TURN_ACTION_COMBINED_1)) {
            joins_attack = 1;
            if ((dungeon_player_actor->actor.action_state_flags & PLAYER_ATTACK_JOINABLE) &&
                !(dungeon_player_actor->actor.action_state_flags & PLAYER_ATTACK_JOINED) &&
                ((unsigned short)dungeon_player_actor->actor.action_data.halves.high == 0)) {
                dungeon_player_actor->actor.action_state_flags |= PLAYER_ATTACK_JOINED;
                dungeon_player_actor->actor.action_data.halves.high++;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
            } else {
                advance_status_timers(object);
                object->creature.pending_turn_updates--;
                actor->action_callback.handler = next_state;

                return;
            }
        } else {
            if ((turn_flags & TURN_PLAYER_STEP) || ((try_claim_dungeon_action_slot(object) << 16) != 0)) {
                return;
            }
            start_camera_tracking_if_near(NODE_HEADER(object), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            if ((try_claim_dungeon_action_slot(object) << 16) != 0) {
                return;
            }
        }
        if (!joins_attack) {
            if (object->creature.state_flags & ACTOR_CONFUSED) {
                s32 property_flags;
                property_flags = object->creature.property_flags;
                if (!(property_flags & ACTOR_CONFUSION_ROLLED)) {
                    property_flags |= ACTOR_CONFUSION_ROLLED;
                    object->creature.property_flags = property_flags;
                    object->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
                }
            }

            action_flags = &object->creature.action_flags;
            if (!(*action_flags & ACTOR_ACTION_AUTOMATIC)) {
                action_code = *action_flags;
                action_code &= ACTOR_ACTION_CODE_MASK;
                slot_or_spell = action_code;
                slot_or_spell--;
                type_table = spell_definitions;
                slot_or_spell = object->creature.abilities[slot_or_spell].id;
                spell_def = type_table + slot_or_spell;
                if ((spell_def->aim == SPELL_AIM_TARGET) && (object->creature.target == NULL)) {
                    object->creature.target = scan_actor_along_heading(
                        object,
                        sprite->tile_x,
                        sprite->tile_y,
                        object->creature.facing,
                        spell_def->range);
                }
            }
        } else {
            dungeon_player_actor->message_actor = object;
        }

        actor->action_id = ACTOR_STATE_SPELL;
        actor->action_phase = 0;
        actor->action_callback.handler = NULL;
        if (direction_table != NULL) {
            SELECT_VIEW_FRAMES(sprite, direction_table, object->creature.facing);
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
