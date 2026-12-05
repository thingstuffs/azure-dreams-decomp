#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/dungeon_floor.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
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
struct EntityLinkNode;
extern u8 resident_globals_page[];


typedef struct S_800CB9DC_7 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_800CB9DC_7;   /* page14 in advance_go_up_trap_sequence */

typedef struct S_800CB9DC_9 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_800CB9DC_9;   /* page14_again in advance_go_up_trap_sequence */

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Updates go-up trap motion, then advances the player or removes the affected actor. */
void advance_go_up_trap_sequence(TrapOwnedTimedEffectBody *trap_state, struct ObjectPosition *motion_state_in, struct SpriteFrameState *animation_in) {
    ObjectPosition *motion_state = motion_state_in;
    SpriteFrameState *animation= animation_in;
    SpriteFrameState *actor_data;
    s32 tile_mask;
    s32 vertical_speed;
    s16 elapsed_frames;
    ObjectPosition *position;
    ActorRecord *actor;

    advance_sprite_animation_and_textures(animation);
    actor = trap_state->owner;
    actor_data = NODE_HEADER(actor)->sprite;
    position = NODE_HEADER(actor)->position;
    vertical_speed = motion_state->velocity_z.v + 0xFFFA0000;
    motion_state->velocity_z.v = vertical_speed;
    position->z.v += vertical_speed;
    elapsed_frames = trap_state->ticks_remaining + 1;
    trap_state->ticks_remaining = elapsed_frames;
    if ((elapsed_frames >= 0x41) || ((animation_in = (void *)(u32)(animation->flags & 0x8000), (u32)animation_in) != 0)) {
        if (actor == dungeon_actor_ring_anchor) {
            DungeonFloorGenerationState *trap_counts;
            u8 transition_id;
            u8 *transition_page;
            u32 floors_ascended;
            u16 go_up_trap_count;

            if (GAME_STATE->log.head.flags & 4) {
                request_scene_dispatch_state(3U);
            } else {
                snapshot_inventory_and_familiars(actor);
                snapshot_inventory_familiar_records();
                check_action_boundary_and_set_flag();
                transition_page = resident_globals_page;
                trap_counts = &floor_generation_state;
                transition_id = transition_page[0x2E6B];
                floors_ascended = GAME_STATE->dungeon_floor + 1;
                go_up_trap_count = trap_counts->floor_number;
                go_up_trap_count++;
                GAME_STATE->dungeon_floor = floors_ascended;
                trap_counts->floor_number = go_up_trap_count;
                request_scene_dispatch_state(transition_id);
                mark_sprite_resources_for_purge();
            }
        } else {
            {
                s32 tile_x;
                s32 tile_y;
                s32 actor_flags;

                actor_flags = actor->flags1C;
                tile_x = actor_data->tile_x;
                tile_y = actor_data->tile_y;
                tile_mask = 0x3000;
                if (actor_flags & 0x2000) {
                    tile_mask = 0x300;
                }
                update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
            }
            detach_record_and_update_slot_state(actor);
            unlink_entity_node((struct EntityLinkNode *)actor);
            {
                S_800CB9DC_7 *status_page;
                DungeonGlobalStatus *actor_counts;
                s32 global_flags;
                u16 actor_count;

                /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
                status_page = (S_800CB9DC_7 *)0x80080000;
                actor_counts = &g_dungeon_status;
                NODE_HEADER(actor)->flags |= NODE_REMOVE;
                global_flags = status_page->unk_14A0 | 0x8000;
                actor_count = actor_counts->activity_counts.parts.pending_action_count;
                actor_count--;
                status_page->unk_14A0 = global_flags;
                actor_counts->activity_counts.parts.pending_action_count = actor_count;
            }
        }
        {
            s32 global_flags;
            u16 removal_flags;

            removal_flags = NODE_HEADER(trap_state)->flags;
            NODE_HEADER(trap_state)->flags = removal_flags | 0x8000;
            global_flags = object_flag_block.flags;
            global_flags |= 0x8000;
            object_flag_block.flags = global_flags;
        }
    }
}
/* The incoming animation parameter is reused for the masked condition value.
 * Combining that mask leaves the halfword load in a temporary; the earlier
 * references still put the animation pointer before trap_state in allocation.
 * Fused load/update expressions give the two counter blocks their local order. */
