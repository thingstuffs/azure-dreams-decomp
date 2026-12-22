#include "common.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/player/action_handlers_data.h"

/* Reset object state, clear flag 0x10, and invoke the state handlers. */
void begin_throw_carried_object(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    object->action_id = PLAYER_STATE_THROW;
    object->action_phase = 0;
    object->action_callback.handler = 0;
    play_sound_if_enabled(0x512);
    object->action_work.player.input_flags &= 0xFFEF;
    append_packed_action_record(actor, 0x30, object->action_timer, 0);
}
