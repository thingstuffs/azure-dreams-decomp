#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/data.h"
#include "dungeon/monster/viper.h"

/* Start the actor's hit reaction: clear its flags, give it a random spin and arm the matching sprite frame. */
void start_actor_hit_reaction(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part_b, ActorRecord *actor) {
    s32 value;

    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = 0;
        body->action_id = VIPER_STATE_GRAB_ITEM;
        body->action_phase = 0;
        if (actor->flags1C & ACTOR_CONFUSED) {
            value = actor->flags14;
            if (!(value & ACTOR_CONFUSION_ROLLED)) {
                value |= ACTOR_CONFUSION_ROLLED;
                actor->flags14 = (s32)value;
                actor->facing = (actor->facing + ((generate_random_value() & 7) << 9));
            }
        }
        body->action_timer = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->pending_turn_updates--;
        part_b->frameTable = viper_frame_set_1;
        select_sprite_entry(part_b, viper_frame_set_1[VIEW_DIRECTION(actor->facing)], 0);
    }
}
