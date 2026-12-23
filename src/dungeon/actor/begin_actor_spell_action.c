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

/* Updates the object action state and applies direction data to its target. */
void begin_actor_spell_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_table, ActorActionHandler next_state) {
    ActorRecord *object;
    s32 special_action;
    DefEntry *type_data;
    DefEntry *type_table;
    u16 *slot_flags;
    u16 input_flags;
    s32 slot_offset;
    s32 type_index;

    object = actor;
    object->movement_queue_state &= PATH_LENGTH_MASK;
    input_flags = g_dungeon_status.flags;
    special_action = 0;

    if (!(input_flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP))) {
        if ((object->flags1C & ACTOR_PLAYER_SIDE) &&
            (((s16)object->action_flags & ACTOR_ACTION_CODE_MASK) >= 5)) {
            special_action = 1;
            if (((*(s32 *)&dungeon_actor_ring_anchor->action_state_flags & 0x3000) == 0x2000) &&
                ((unsigned short)dungeon_actor_ring_anchor->action_data.halves.high == 0)) {
                dungeon_actor_ring_anchor->action_state_flags |= 0x1000;
                dungeon_actor_ring_anchor->action_data.halves.high++;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
            } else {
                advance_status_timers(object);
                object->pending_turn_updates--;
                actor->action_callback.handler = next_state;

                return;
            }
        } else {
            if ((input_flags & TURN_PLAYER_STEP) || ((try_claim_dungeon_action_slot(object) << 16) != 0)) {
                return;
            }
            select_nearby_target_and_initialize_slot(NODE_HEADER(object), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            if ((try_claim_dungeon_action_slot(object) << 16) != 0) {
                return;
            }
        }
        if (!special_action) {
            if (object->flags1C & ACTOR_CONFUSED) {
                s32 object_flags;
                object_flags = object->flags14;
                if (!(object_flags & ACTOR_CONFUSION_ROLLED)) {
                    object_flags |= ACTOR_CONFUSION_ROLLED;
                    object->flags14 = object_flags;
                    object->facing += (generate_random_value() & 7) << 9;
                }
            }

            slot_flags = &object->action_flags;
            if (!(*slot_flags & ACTOR_ACTION_AUTOMATIC)) {
                slot_offset = *slot_flags;
                slot_offset &= 0x3FFF;
                type_index = slot_offset;
                type_index--;
                type_table = item_action_definitions;
                type_index = object->abilities[type_index].id;
                type_data = type_table + type_index;
                if ((type_data->kind == SPELL_AIM_TARGET) && (object->target == 0)) {
                    object->target = scan_actor_along_heading(
                        object,
                        sprite->tile_x,
                        sprite->tile_y,
                        object->facing,
                        type_data->range);

                }
            }
        } else {
            ((PlayerRecord *)dungeon_actor_ring_anchor)->message_actor = object;
        }

        actor->action_id = ACTOR_STATE_SPELL;
        actor->action_phase = 0;
        actor->action_callback.handler = 0;
        if (direction_table != 0) {
            sprite->frameTable = direction_table;
            select_sprite_entry(
                sprite,
                direction_table[VIEW_DIRECTION(object->facing)],
                0);
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }

}
