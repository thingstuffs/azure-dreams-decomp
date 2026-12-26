#include "common.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"

/* Reset object state, clear flag 0x10, and invoke the state handlers. */
void begin_throw_carried_object(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    object->action_id = PLAYER_STATE_THROW;
    object->action_phase = 0;
    object->action_callback.handler = 0;
    play_sound_if_enabled(AUDIO_THROW);
    object->action_work.player.input_flags &= ~PLAYER_ON_GROUND;
    append_packed_action_record(actor, LOG_ACTION_JUMP_OR_THROW, object->action_timer, 0);
}
