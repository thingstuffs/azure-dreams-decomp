#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "engine/entity/effect_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/transition_slots.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/player/position.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "dungeon/player/action_handlers_data.h"


/* Initializes action state and animation, then handles the current tile type. */
void begin_special_tile_transition(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 tile_type;
    s16 slot_index;

    body->action_id = PLAYER_STATE_FLOOR_EXIT;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    clear_player_linked_action_flags();
    if ((s16)get_entity_effect_value(actor, STATUS_FROG) == 0) {
        sprite->frameTable = player_wait_frames;
        set_sprite_animation_frame(sprite, player_wait_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
    }
    tile_type = lookup_definition_pair_value(sprite->tile_x, sprite->tile_y);
    if (tile_type == 3) {
        slot_index = reserve_transition_slot(6, 0x20);
        transition_runtime_slot_index = slot_index;
        runtime_transition_slots[slot_index].blend_mode = 1;
        body->action_phase = 0x10;
        return;
    }
    if (tile_type == 4) {
        GAME_STATE->dungeon_mode_state = 2;
        mark_category_items(2);
    }
}
