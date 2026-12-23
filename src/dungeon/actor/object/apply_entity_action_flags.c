#include "dungeon/player/actor_sprite_sources.h"
#include "shared/actor_status_flags.h"
#include "slus.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/animation.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "dungeon/player.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/object.h"
#include "engine/util.h"
#include "slus/data.h"







#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/tile.h"

/* Applies an action to the object's flags and tile state, then updates the object. */
void apply_entity_action_flags(ActorRecord *actor, s32 action) {
    s32 clear_mask;
    s32 enable_clear_mask;
    s32 set_mask;
    s32 disable_clear_mask;
    SpriteFrameState **reset_slot;
    s32 updated_flags;
    s32 reset_index;
    SpriteFrameState *update_state;
    u8 tile_x;
    u8 tile_y;
    SpriteFrameState *target_sprite;

    switch ((s16) (action - 1)) {
    case STATUS_SLEEP - 1:
        actor->flags1C |= ACTOR_ASLEEP;
        break;
    case STATUS_CONFUSION - 1:
        actor->flags1C |= ACTOR_CONFUSED;
        break;
    case STATUS_BLIND - 1:
        actor->flags1C = ((actor->flags1C & ~ACTOR_PLAYER_AWARE) | ACTOR_BLIND);
        break;
    case STATUS_PARALYSIS - 1:
        actor->flags1C |= ACTOR_PARALYZED;
        break;
    case STATUS_POISON - 1:
        actor->flags1C |= ACTOR_POISONED;
        break;
    case STATUS_MAGIC_BIND - 1:
        actor->flags1C |= ACTOR_MAGIC_BOUND;
        break;
    case STATUS_CURSE - 1:
        actor->flags1C |= ACTOR_CURSED;
        break;
    case STATUS_ANGER - 1:
        actor->flags1C |= ACTOR_ANGRY;
        break;
    case STATUS_NO_TILE_OCCUPANCY - 1:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, clear_mask);
        break;
    case STATUS_PLAYER_SIDE - 1:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        enable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            enable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, enable_clear_mask);
        updated_flags = actor->flags1C | ACTOR_PLAYER_SIDE;
        actor->flags1C = updated_flags;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (updated_flags & ACTOR_PLAYER_SIDE) {
            set_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        cycle_map_cell_flags(tile_x, tile_y, set_mask);
        break;
    case STATUS_BRAINWASH - 1:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        disable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            disable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, disable_clear_mask);
        actor->flags1C &= ~ACTOR_PLAYER_SIDE;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = 0x3000;
        cycle_map_cell_flags(tile_x, tile_y, set_mask);
        break;
    case STATUS_FROG - 1:
        set_packed_2bit_flag(0x2E, 0);
        if (actor->flags14 & ACTOR_STAND_IN) {
            begin_actor_flagged_action(actor, NODE_HEADER(actor)->position, NODE_HEADER(actor)->sprite,
                actor);
            return;
        }
        reset_actor_animation_state(actor);
        if (actor->species != 0) {
            break;
        }
        restore_player_control_callback(actor, actor);
        update_state = &reference_tile_object;
        update_state->frameTable = actor_default_frames;
        select_record_entry_and_value(update_state,
            actor_default_frames[VIEW_DIRECTION(actor->facing)], 0);
        reset_index = 3;
        reset_slot = sprite_resource_pointer_slots;
        reset_slot += 3;
        while (reset_index >= 0) {
            *reset_slot = 0;
            reset_index -= 1;
            reset_slot -= 1;
        }
    }
    apply_entity_effects(actor);
}
