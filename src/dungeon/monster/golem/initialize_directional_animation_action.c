#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "shared/object_node.h"
#include "dungeon/data.h"



/* Initialize the entity's action state and directional animation when allowed. */
s32 initialize_directional_animation_action(ActorRecord *state_ptr, ObjectPosition *action_arg, SpriteFrameState *sprite_ptr, ActorRecord *entity_ptr) {
    ActorRecord *state = state_ptr;
    SpriteFrameState *sprite= sprite_ptr;
    ActorRecord *entity = entity_ptr;

    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000)) {
        if ((entity->action_flags & 0x8000) || !(g_dungeon_status.flags & 8)) {
            if ((try_claim_dungeon_action_slot(entity) << 16) == 0) {
                apply_camera_offset_and_select_target(NODE_HEADER(entity), action_arg, 8, 0x300);
                if ((try_claim_dungeon_action_slot(entity) << 16) == 0) {
                    state->action_id = 0x18;
                    state->action_phase = 0;
                    state->unk_8C.handler = 0;
                    sprite->frameTable = golem_action_24_direction_frames;
                    select_sprite_entry(sprite, golem_action_24_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100)
                        >> 9) & 7], 0);
                    advance_status_timers(entity);
                    entity->pending_turn_updates--;
                    return 0;
                }
            }
        }
    }
    return -1;
}
