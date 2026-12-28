#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "shared/actor_status_flags.h"


/* Resets the player's sleep action state and installs the directional sleep animation. */
void begin_player_sleep_action(void *record_arg, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity) {
    ActorRecord *record = record_arg;
    /* The shared data pointer is kept in the local data to match the original. */
    u8 *data;
    s32 mask;

    record->action_id = ACTOR_STATE_ASLEEP;
    record->action_phase = 0;
    record->action_callback.handler = 0;
    record->action_timer = 0;
    clear_player_linked_action_flags();
    mask = ~ACTOR_PARALYZED;
    /* mask is set before data is loaded because the original does it in this order. */
    data = &player_sleep_direction_frames;
    entity->creature.state_flags &= mask;
    sprite->frameTable = data;
    set_sprite_animation_frame(sprite, data[VIEW_DIRECTION(entity->creature.facing)], 0, 1);
}
