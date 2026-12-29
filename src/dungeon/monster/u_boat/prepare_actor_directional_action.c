#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/status.h"

struct ObjectPosition;
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/player/object.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

/* Starts U-Boat's spell once it has the action slot, or joins the player's attack when allowed; shows the facing
 * frames, if given, and counts the action as pending. */
void begin_u_boat_spell_or_join_attack(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *action_sprite, u8 *frame_table, ActorActionHandler fallback_handler)
{
    ActorRecord *self;
    ActorRecord *player;
    SpellDefinition *action_table;
    SpellDefinition *action_entry;
    u16 *action_flags;
    s32 action_word;
    s32 combined;
    s32 selection_index;
    s32 entry_index;
    s32 state_flags;

    combined = 0;
    self = entity;
    self->creature.movement_queue_state &= PATH_LENGTH_MASK;

    if ((self->creature.state_flags & ACTOR_PLAYER_SIDE) && (((s16)self->creature.action_flags & ACTOR_ACTION_CODE_MASK) >= TURN_ACTION_COMBINED_1)) {
        combined = 1;
        if ((unsigned short)dungeon_player_actor->actor.action_data.halves.high == 2) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }

        player = &dungeon_player_actor->actor;
        if ((player->action_state_flags & PLAYER_ATTACK_JOINABLE) && !(player->action_state_flags & PLAYER_ATTACK_JOINED) &&
            (u16)player->action_data.halves.high != combined) {
            player->action_data.halves.high = combined;
            player->action_state_flags |= PLAYER_ATTACK_JOINED;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        } else {
            advance_status_timers(self);
            self->creature.pending_turn_updates--;
            entity->action_callback.handler = fallback_handler;
            return;
        }
    } else {
        if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
            return;
        }
        if ((try_claim_dungeon_action_slot(self) << 16) != 0) {
            return;
        }

        start_camera_tracking_if_near(NODE_HEADER(self), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if ((try_claim_dungeon_action_slot(self) << 16) != 0) {
            return;
        }
    }
    if (combined == 0) {
        if (self->creature.state_flags & ACTOR_CONFUSED) {
            state_flags = self->creature.property_flags;
            if (!(state_flags & ACTOR_CONFUSION_ROLLED)) {
                state_flags |= ACTOR_CONFUSION_ROLLED;
                self->creature.property_flags = state_flags;
                self->creature.facing += (generate_random_value() & 7) << 9;
            }
        }

        action_flags = &self->creature.action_flags;
        if (!(*action_flags & ACTOR_ACTION_AUTOMATIC)) {
            action_word = *action_flags;
            selection_index = action_word & 0x3FFF;
            entry_index = selection_index - 1;
            action_table = spell_definitions;
            entry_index = self->creature.abilities[entry_index].id;
            action_entry = &action_table[entry_index];
            if (action_entry->aim == SPELL_AIM_TARGET) {
                self->creature.target =
                    scan_actor_along_heading(self,
                                  action_sprite->tile_x,
                                  action_sprite->tile_y,
                                  self->creature.facing,
                                  action_entry->range);
            }
        }
        entity->action_id = ACTOR_STATE_SPELL;
    } else {
        entity->action_id = ACTOR_STATE_SPELL;
    }

    entity->action_phase = 0;
    entity->action_callback.handler = 0;

    if (frame_table != 0) {
        action_sprite->frameTable = frame_table;
        selection_index = (g_game_work.view.camera_rotation.parts.viewAngle + self->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(action_sprite, frame_table[selection_index & DIRECTION_MASK], 0);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count++;

}
