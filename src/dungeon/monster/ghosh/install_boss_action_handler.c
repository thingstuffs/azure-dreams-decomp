#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"

#include "shared/entity.h"
#include "shared/actor_action_flags.h"





/* Install the boss action handler and clear the flag owner's high action bit. */
void install_boss_action_handler(ActorRecord *object, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *flag_owner) {
    object->unk_8C.handler = &update_boss_actor_action;
    flag_owner->action_flags = (u16) (flag_owner->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
}
