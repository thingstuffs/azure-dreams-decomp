#include "dungeon/actor/actor_page.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/dungeon_floor.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/runtime_dispatch.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/item.h"
#include "engine/texture.h"
#include "dungeon/system.h"
#include "dungeon/effect/trap.h"
#include "dungeon/actor.h"
#include "engine/resource.h"
#include "shared/object_node.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/action_log_codes.h"

/* Go-up trap: throws its victim upward, then removes it; the player goes up a floor instead, or to the title on a
 * demo floor. */
void update_go_up_trap_sequence(TrapOwnedTimedEffectBody *trap_state, struct ObjectPosition *motion_state,
                                struct SpriteFrameState *sprite) {
    SpriteFrameState *actor_sprite;
    ObjectPosition *position;
    ActorRecord *actor;

    advance_sprite_animation_and_textures(sprite);
    actor = trap_state->owner;
    actor_sprite = NODE_HEADER(actor)->sprite;
    position = NODE_HEADER(actor)->position;
    motion_state->velocity_z.v -= WORLD_UNITS(6);
    position->z.v += motion_state->velocity_z.v;
    if ((++trap_state->ticks > 64) || (sprite->flags & SPRITE_OFFSCREEN)) {
        if (actor == &dungeon_player_actor->actor) {
            if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
                request_scene_dispatch_state(SCENE_TITLE);
            } else {
                snapshot_inventory_and_familiars(dungeon_player_actor);
                snapshot_inventory_familiar_records();
                set_music_hold_for_floor_change();
                GAME_STATE->dungeon_floor++;
                floor_generation_state.floor_number++;
                request_scene_dispatch_state(current_scene);
                mark_sprite_resources_for_purge();
            }
        } else {
            s32 tile_x = actor_sprite->tile_x;

            /* BYTES: The parameter takes the actor's sprite here; read through actor_sprite alone, two parameters change registers. */
            sprite = actor_sprite;
            update_map_cell_flags_with_item_limit(tile_x, sprite->tile_y,
                                                  (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                      ? TILE_PLAYER_SIDE_COUNT_MASK
                                                      : TILE_OTHER_SIDE_COUNT_MASK);
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);

            NODE_MARK_REMOVE(actor);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }

        NODE_MARK_REMOVE(trap_state);
    }
}
