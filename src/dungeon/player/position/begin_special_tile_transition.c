#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "engine/entity/effect_slots.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/transition_slots.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/player/position.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/floor_flags.h"
#include "shared/dungeon_floor.h"

/* Begin the floor exit. Fade out at the way out, or switch modes and mark items at the second tower entrance. */
void begin_special_tile_transition(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    s16 tile_type;
    s16 slot_index;

    body->action_id = PLAYER_STATE_FLOOR_EXIT;
    body->action_phase = FLOOR_EXIT_BEGIN;
    body->action_callback.handler = NULL;
    clear_player_linked_action_flags();
    if (get_entity_effect_value(&actor->creature, STATUS_FROG) == 0) {
        sprite->frameTable = player_wait_frames;
        set_sprite_animation_frame(sprite, player_wait_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
    }
    tile_type = get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y);
    if (tile_type == FLOOR_MARKER_WAY_OUT) {
        slot_index = reserve_transition_slot(SCREEN_FADE_OUT, 32);
        transition_runtime_slot_index = slot_index;
        runtime_transition_slots[slot_index].blend_mode = SCREEN_FADE_ADD;
        body->action_phase = FLOOR_EXIT_LEAVE_TOWER;
        return;
    }
    if (tile_type == FLOOR_MARKER_SECOND_TOWER) {
        GAME_STATE->dungeon_mode_state = DUNGEON_MODE_SECOND_TOWER;
        mark_category_items(DUNGEON_MODE_SECOND_TOWER);
    }
}
