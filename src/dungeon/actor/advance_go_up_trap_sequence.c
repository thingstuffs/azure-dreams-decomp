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

/* Updates go-up trap motion, then advances the player or removes the affected actor. */
void advance_go_up_trap_sequence(TrapOwnedTimedEffectBody *trap_state, struct ObjectPosition *motion_state, struct SpriteFrameState *sprite) {
    SpriteFrameState *animation = sprite;
    SpriteFrameState *actor_data;
    s32 tile_mask;
    s32 vertical_speed;
    ObjectPosition *position;
    ActorRecord *actor;

    advance_sprite_animation_and_textures(animation);
    actor = trap_state->owner;
    actor_data = NODE_HEADER(actor)->sprite;
    position = NODE_HEADER(actor)->position;
    vertical_speed = motion_state->velocity_z.v + (-0x60000);
    motion_state->velocity_z.v = vertical_speed;
    position->z.v += vertical_speed;
    trap_state->ticks_remaining++;
    if ((trap_state->ticks_remaining >= 0x41) || ((sprite = (void *)(u32)(animation->flags & SPRITE_OFFSCREEN), (u32)sprite) != 0)) {
        if (actor == dungeon_actor_ring_anchor) {
            DungeonFloorGenerationState *trap_counts;
            u8 transition_id;

            if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
                request_scene_dispatch_state(3U);
            } else {
                snapshot_inventory_and_familiars(actor);
                snapshot_inventory_familiar_records();
                check_action_boundary_and_set_flag();
                trap_counts = &floor_generation_state;
                transition_id = scene_mode_code;
                GAME_STATE->dungeon_floor++; trap_counts->floor_number++;
                request_scene_dispatch_state(transition_id);
                mark_sprite_resources_for_purge();
            }
        } else {
            s32 tile_x;
            s32 tile_y;

            tile_x = actor_data->tile_x;
            tile_y = actor_data->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor->flags1C & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);

            NODE_MARK_REMOVE(actor);
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }

        NODE_MARK_REMOVE(trap_state);
    }
}
/* The incoming animation parameter is reused for the masked condition value.
 * Combining that mask leaves the halfword load in a temporary; the earlier
 * references still put the animation pointer before trap_state in allocation.
 * Fused load/update expressions give the two counter blocks their local order. */
