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

/* Starts Viper's egg grab once no activity is pending; a confused Viper first turns at random. */
void begin_viper_egg_grab(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    s32 property_flags;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = VIPER_STATE_GRAB_EGG;
        body->action_phase = 0;
        if (actor->creature.state_flags & ACTOR_CONFUSED) {
            property_flags = actor->creature.property_flags;
            if (!(property_flags & ACTOR_CONFUSION_ROLLED)) {
                property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.property_flags = property_flags;
                actor->creature.facing += (generate_random_value() & DIRECTION_MASK) << DIRECTION_SHIFT;
            }
        }
        body->action_timer = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->creature.pending_turn_updates--;
        SELECT_VIEW_FRAMES(sprite, viper_egg_grab_direction_frames, actor->creature.facing);
    }
}
