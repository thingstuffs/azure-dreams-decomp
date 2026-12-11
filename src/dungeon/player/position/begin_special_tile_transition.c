#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "engine/entity/effect_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/transition_slots.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "records/Rec_func_8008D024_arg0.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/player/position.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics.h"
#include "engine/scene.h"


/* Initializes action state and animation, then handles the current tile type. */
void begin_special_tile_transition(ActorRecord *state, ObjectPosition *unused_position, SpriteFrameState *entity, ActorRecord *actor) {
    s16 tile_type;
    s16 slot_index;

    state->action_id = 0x25;
    state->action_phase = 0;
    state->unk_8C.word = 0;
    clear_player_linked_action_flags();
    if ((s16)get_entity_effect_value(actor, STATUS_FROG) == 0) {
        entity->frameTable = player_wait_frames;
        set_sprite_animation_frame(entity, player_wait_frames[((s32)(g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0, 1);
    }
    tile_type = lookup_definition_pair_value(entity->tile_x, entity->tile_y);
    if (tile_type == 3) {
        slot_index = reserve_transition_slot(6, 0x20);
        transition_runtime_slot_index = slot_index;
        runtime_transition_slots[slot_index].blend_mode = 1;
        state->action_phase = 0x10;
        return;
    }
    if (tile_type == 4) {
        GAME_STATE->dungeon_mode_state = 2;
        mark_category_items(2);
    }
}
