#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"

/* Selects the target's input handler from flags and clears global state when the update returns zero. */
void finish_player_action_animation(ActorRecord *target, ObjectPosition *unused, SpriteFrameState *flag_data, ActorRecord *source) {
    ActorActionHandler handler;
    if (!(source->flags1C & ACTOR_CARRYING)) {
        if (flag_data->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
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
