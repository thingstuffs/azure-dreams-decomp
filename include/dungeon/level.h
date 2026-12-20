#ifndef DUNGEON_LEVEL_H
#define DUNGEON_LEVEL_H
#include "dungeon/actor/lifecycle.h"
#include "common.h"
#include "dungeon/level/tile_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Camera slot body installed by initialize_random_effect_position. */
typedef struct DungeonOpeningCameraWork {
    void *unk_00;
    u8 pad_04[8];
    ObjectPosition *target_position;
    s32 depth_offset;
    s32 unk_14;
    s32 phase;
    u8 pad_1C[8];
    s16 remaining_ticks;
    s16 target_depth;
} DungeonOpeningCameraWork;

/* MapGrid.cells contains six-byte entries. The terrain sampler and the
 * settling-mesh constructor use the same index into MapGrid.cell_faces. */
typedef struct TerrainMapCell {
    u16 face_index;
    s16 height_offset;
    u16 flags;
} TerrainMapCell;

void bank_selector_no_op(s32 selector);
s32 find_first_free_map_entry(void);
s16 classify_adjacent_tile_height(u32 direction_bits, ObjectPosition *position, SpriteFrameState *actor,
    u32 source_height, s32 height_offset);
s32 can_push_adjacent_actor(ActorRecord *facing_state, ActorRecord *actor, s16 tile_x, s16 tile_y,
    s16 initial_height);
s16 find_entry_at_tile_coordinates(s16 x, s16 y, s16 z);
s32 find_valid_nearby_position(ActorRecord *entry, s16 target_x, s16 target_y, s16 *out_x, s16 *out_y);
s32 is_neighbor_tile_blocked(s16 origin_x, s16 origin_y, s32 direction);

s32 select_floor_item_with_special_overrides(s8 *out_group, s8 *out_index, s32 unused, s32 skip_special);
void build_dungeon_floor(void);
struct TrackedSpriteEffect;
s32 traverse_nodes_and_render_unflagged(struct TrackedSpriteEffect *node);


void render_projected_sprite_with_depth_bias(ObjectPosition *position, SpriteFrameState *sprite, s16 world_z, s32 depth_bias);

void install_trap_handler_after_floor_trap_check(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *source, ActorRecord *target);

/* dungeon/level/terrain_surface_height_g00351.c */
s32 sample_terrain_surface_height(s32 x, s32 y, s16 min_height);


/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 place_floor_trap_at_tile(s16 x, s16 y, s16 z, s32 type_id, struct ObjectNodeHeader *attached_node);

void apply_scaled_entity_velocity(struct ActorRecord *entity);
void process_unflagged_linked_entries(struct ObjectNodeHeader *first_node);
void process_unflagged_linked_entries_alt(struct ObjectNodeHeader *first_node);


struct Source;
s32 call_slot_handler_and_update_status(s32 handler_id, ActorRecord *object, s32 slot_id, s8 update_state);
void *get_lift_target_at_tile(ActorRecord *source, s16 target_x, s16 target_y);
s32 update_object_coordinates_if_valid(SpriteFrameState *object, ActorRecord *context);

s16 get_offset_map_cell_value_and_flags(s16 x, s16 y, s16 offset_index, u16 *flags);

void clear_slot_and_detach_entity(s32 slot_index);
s32 render_active_sprite_parts_and_shadows(void *unused_0, ObjectPosition *unused_1, SpriteFrameState *render_params);

#include "shared/object_node.h"
void insert_node_before_primary_actor(ObjectNodeHeader *entry);

s32 find_directional_entry_and_clear_flag(s32 origin_x, s32 origin_y, u32 direction, s16 search_param);
void process_active_slots_at_coordinates(s16 x, s16 y);

extern void clear_dungeon_cell_entries(void);

extern void clear_dungeon_object_entries(void);

void apply_state_index_tile_masks(void);
s32 measure_directional_stopping_distance(u32 direction_flags, ObjectPosition *origin, SpriteFrameState *sprite, u16 max_steps);

void clear_thirty_six_table_fields(void);

/* get_lift_target_at_tile: the non-null result when no lift target node could be created. */
#define LIFT_TARGET_NOT_CREATED ((void *)1)

/* Floor generation state shared by the generator (generate.c) and the spawner (spawn.c). */
extern s32 floor_loaded_content_flags[];
extern u8 floor_species_pool[];

#endif
