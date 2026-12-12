#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"

/* Selects the target's input handler from flags and clears global state when the update returns zero. */
void finish_player_action_animation(ActorRecord *target, ObjectPosition *unused, SpriteFrameState *flag_data, ActorRecord *source) {
    ActorActionHandler handler;
    if (!(source->flags1C & 0x100000)) {
        if (flag_data->flags & 0xE000) {
            handler = handle_player_input;
        } else {
            return;
        }
    } else {
        handler = handle_carrying_player_input;
    }

    target->unk_8C.handler = handler;
    if ((can_entity_gain_level(source) << 16) == 0) {
        g_dungeon_status.active_actor = 0;
    }
}
