#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/motion.h"
#include "engine/graphics.h"
#include "dungeon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Set the entity to ACTOR_STATE_RECOIL and select its directional sprite frame when ready. */
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames) {
    if (body->hp_delta > 0) {
        apply_actor_delta_and_cap_value(body, position, sprite, body);
        return 0;
    }
    g_dungeon_status.pending_display_owner = (ObjectNodeHeader *)body - 1;
    body->action_id = 7;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    if (direction_frames != 0) {
        if (!(body->flags1C & ACTOR_PARALYZED)) {
            sprite->frameTable = direction_frames;
            select_sprite_entry(sprite, *(direction_frames + VIEW_DIRECTION(body->facing)), 0);
        }
    }
    return 1;
}
