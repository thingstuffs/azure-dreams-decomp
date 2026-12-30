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
#include "shared/monster_ids.h"

/* Apply immediate flags, occupancy changes or frog transformation, then recalculate stats. A stand-in given frog
 * status fades out instead. */
void apply_actor_status_effect(ActorRecord *actor, s32 status_type) {
    s32 clear_mask;
    s32 enable_clear_mask;
    s32 set_mask;
    s32 disable_clear_mask;
    SpriteFrameState **reset_slot;
    s32 updated_flags;
    s32 reset_index;
    SpriteFrameState *player_sprite;
    u8 tile_x;
    u8 tile_y;
    SpriteFrameState *target_sprite;

    switch ((s16)status_type) {
    case STATUS_SLEEP:
        actor->creature.state_flags |= ACTOR_ASLEEP;
        break;
    case STATUS_CONFUSION:
        actor->creature.state_flags |= ACTOR_CONFUSED;
        break;
    case STATUS_BLIND:
        actor->creature.state_flags = ((actor->creature.state_flags & ~ACTOR_PLAYER_AWARE) | ACTOR_BLIND);
        break;
    case STATUS_PARALYSIS:
        actor->creature.state_flags |= ACTOR_PARALYZED;
        break;
    case STATUS_POISON:
        actor->creature.state_flags |= ACTOR_POISONED;
        break;
    case STATUS_MAGIC_BIND:
        actor->creature.state_flags |= ACTOR_MAGIC_BOUND;
        break;
    case STATUS_CURSE:
        actor->creature.state_flags |= ACTOR_CURSED;
        break;
    case STATUS_ANGER:
        actor->creature.state_flags |= ACTOR_ANGRY;
        break;
    case STATUS_NO_TILE_OCCUPANCY:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, clear_mask);
        break;
    case STATUS_PLAYER_SIDE:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        enable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            enable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, enable_clear_mask);
        updated_flags = actor->creature.state_flags | ACTOR_PLAYER_SIDE;
        actor->creature.state_flags = updated_flags;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (updated_flags & ACTOR_PLAYER_SIDE) {
            set_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(tile_x, tile_y, set_mask);
        break;
    case STATUS_BRAINWASH:
        target_sprite = NODE_HEADER(actor)->sprite;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        disable_clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            disable_clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, disable_clear_mask);
        actor->creature.state_flags &= ~ACTOR_PLAYER_SIDE;
        tile_x = target_sprite->tile_x;
        tile_y = target_sprite->tile_y;
        set_mask = TILE_OTHER_SIDE_COUNT_MASK;
        set_tile_flags_or_count_occupant(tile_x, tile_y, set_mask);
        break;
    case STATUS_FROG:
        set_packed_2bit_flag(MONSTER_FROG, CATALOG_MARK_AVAILABLE);
        if (actor->creature.property_flags & ACTOR_STAND_IN) {
            begin_actor_fade_out(actor, NODE_HEADER(actor)->position, NODE_HEADER(actor)->sprite,
                                 actor);
            return;
        }
        turn_actor_into_frog(actor);
        if (actor->creature.species != MONSTER_PLAYER) {
            break;
        }
        restore_player_control_callback(actor, actor);
        player_sprite = &reference_tile_object;
        player_sprite->frameTable = player_frog_direction_frames;
        select_record_entry_and_value(player_sprite,
                                      player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        reset_index = 3;
        reset_slot = sprite_resource_pointer_slots;
        reset_slot += 3;
        while (reset_index >= 0) {
            *reset_slot = NULL;
            reset_index -= 1;
            reset_slot -= 1;
        }
    }
    apply_entity_effects(&actor->creature);
}
