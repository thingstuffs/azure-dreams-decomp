#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/picket.h"
#include "dungeon/data.h"
struct SpriteFrameState;

/* Clears the state flag and, when allowed, resets the entity and selects a directional object value. */
void start_picket_action_if_idle(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *flags = &g_dungeon_status;

    actor->movement_queue_state &= 0x7F;
    if (!(flags->flags & 0x2000) && ((has_pending_dungeon_activity(actor) << 16) == 0)) {
        entity->action_id = 0x18;
        entity->unk_8C.handler = 0;
        entity->action_phase = 0;
        sprite->frameTable = picket_frame_set_4;
        select_sprite_entry(sprite,
                      picket_frame_set_4[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                      0);
        actor->pending_turn_updates--;
        flags->activity_counts.parts.pending_action_count++;
    }
}
