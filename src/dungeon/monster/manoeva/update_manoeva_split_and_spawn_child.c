#include "shared/monster_ids.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "slus/imports.h"
#include "shared/actor_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "dungeon/monster/manoeva/manoeva_split_launch.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/monster/manoeva.h"
#include "engine/entity.h"
#include "sdk/libgte.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Values of ManoevaSplitBody.phase. */
enum ManoevaSplitPhase {
    MANOEVA_SPLIT_FLY = 0, /* Manoeva's split copy flies in an arc and lands at the center of its destination tile */
    /* Wait until the animation has ended or starts again, or the sprite is off the screen */
    MANOEVA_SPLIT_WAIT_TO_SPAWN = 1,
};

/* Free nodes required to spawn a split Manoeva. */
#define MANOEVA_SPLIT_NODE_MINIMUM 3 /* Nodes that the split needs, free or evictable */

/* Flies Manoeva's split copy in an arc to its tile, then tries to spawn a Manoeva there with half the parent's HP and
 * max HP, rounded up. */
void update_manoeva_split_and_spawn_child(ManoevaSplitBody *motion, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    s32 state;
    s32 height_offset;
    ActorRecord *created;
    ActorRecord *source;
    SpriteFrameState *created_sprite;
    ActorNode *parent;
    ActorRecord *child_actor;
    s32 spawn_flags;
    u16 *node_flags;
    s32 landing_x;
    s32 landing_y;
    s32 target_coord_x;
    s32 current_coord_x;
    s32 delta_x;
    s32 target_coord_y;
    s32 current_coord_y;
    s32 delta_y;
    s32 parent_hp;
    u32 child_properties;
    u32 child_state_flags;
    u32 inherited_flags;
    u8 *spawn_variant = NULL;
    u16 side_and_element;
    u16 removal_flags;

    state = motion->phase;
    switch (state) {
    case MANOEVA_SPLIT_FLY:
        target_coord_x = tile_origin(motion->target_tile_x);
        current_coord_x = position->x.w.i - TILE_SIZE / 2;
        delta_x = target_coord_x - current_coord_x;
        position->x.v +=
            (delta_x << 16) / motion->ticks_left;

        target_coord_y = tile_origin(motion->target_tile_y);
        current_coord_y = position->y.w.i - TILE_SIZE / 2;
        delta_y = target_coord_y - current_coord_y;
        position->y.v +=
            (delta_y << 16) / motion->ticks_left;

        height_offset = rsin(motion->ticks_left << 6) >> 4;
        position->z.v += (((motion->target_height - height_offset) - position->z.w.i) << 16) / motion->ticks_left;

        if (motion->ticks_left == 6) {
            select_sprite_entry(sprite, MANOEVA_TRAVEL_GROUP, 0);
        }

        motion->ticks_left--;
        if (motion->ticks_left > 0) {
            break;
        }

        landing_x = motion->target_tile_x;
        landing_x = (landing_x << TILE_SHIFT) + TILE_SIZE / 2;
        position->x.w.i = landing_x;
        landing_y = motion->target_tile_y;
        landing_y = (landing_y << TILE_SHIFT) + TILE_SIZE / 2;
        position->y.w.i = landing_y;
        position->z.w.i = motion->target_height;
        select_sprite_entry(sprite, MANOEVA_LAND_GROUP, 0);
        motion->phase++;
        break;

    case MANOEVA_SPLIT_WAIT_TO_SPAWN:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0) {
            if (find_or_retain_sprite_resource_slot(MONSTER_MANOEVA, MONSTER_SLOT_FLOOR) == NULL) {
                if (find_or_retain_sprite_resource_slot(MONSTER_MANOEVA, MONSTER_SLOT_FAMILIAR) == NULL) {
                    return;
                }
            }
            if (has_enough_available_nodes(MANOEVA_SPLIT_NODE_MINIMUM) == 0) {
                return;
            }

            spawn_flags = MONSTER_SPAWN_READY;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            /* Removal mark through a flags pointer: as a member store, the variant code store moves above it. */
            node_flags = &NODE_HEADER(motion)->flags;
            removal_flags = *node_flags;
            side_and_element = motion->inherited_flags;
            removal_flags |= NODE_REMOVE;
            *node_flags = removal_flags;
            spawn_variant = &entity_spawn_variant_code;
            *spawn_variant = state;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            if (side_and_element & ACTOR_BASE_PLAYER_SIDE) {
                spawn_flags = MONSTER_SPAWN_STAND_IN | MONSTER_SPAWN_READY;
            }

            created = spawn_manoeva(spawn_flags,
                                    motion->target_tile_x,
                                    motion->target_tile_y,
                                    motion->target_height);
            if (created != NULL) {
                u8 *facing_frames;

                init_monster_from_stats(created, MONSTER_MANOEVA);
                created->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
                child_properties = created->creature.property_flags;
                inherited_flags = motion->inherited_flags;
                created->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
                child_state_flags = created->creature.state_flags;
                child_properties |= inherited_flags;
                created->creature.property_flags = child_properties;
                child_state_flags |= motion->inherited_flags;
                created->creature.state_flags = child_state_flags;

                created->creature.level_max_hp =
                    (motion->parent_actor->creature.level_max_hp + 1) >> 1;
                created->creature.max_hp =
                    (motion->parent_actor->creature.max_hp + 1) >> 1;
                parent_hp = motion->parent_actor->creature.hp;
                created->creature.town_monster_slot = TOWN_MONSTER_SPLIT_BODY;
                created->creature.hp = (parent_hp + 1) >> 1;

                source = motion->parent_actor;
                child_actor = created;
                if (source->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    created->action_data.nodes[0] = motion->parent_node;
                } else {
                    if (source->action_data.nodes[0] != NULL) {
                        created->action_data.nodes[0] = source->action_data.nodes[0];
                    }
                }

                parent = (ActorNode *)child_actor->action_data.nodes[0];
                if (parent != NULL) {
                    parent->body.tail.scratch.manoeva.linked_child_count++;
                }

                created_sprite = NODE_HEADER(created)->sprite;
                created_sprite->frameTable = manoeva_action_finish_direction_frames;
                created_sprite->flags |= SPRITE_ANIM_ENDED;
                created_sprite->clut = motion->source_clut;
                facing_frames = created_sprite->frameTable;
                select_sprite_entry(created_sprite,
                                    facing_frames
                                        [VIEW_DIRECTION(created->creature.facing)],
                                    0);
                retain_spawn_resource(MONSTER_MANOEVA, MONSTER_SLOT_FLOOR);
            }
        }
        break;
    }
    advance_sprite_animation_and_textures(sprite);
}
