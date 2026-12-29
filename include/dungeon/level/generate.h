#ifndef DUNGEON_FLOOR_GENERATE_H
#define DUNGEON_FLOOR_GENERATE_H
#include "common.h"
#include "engine/audio/data.h"
#include "engine/audio.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/generation_cell.h"
#include "modules/dungeon_floor_switch_owners.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/game_state.h"
#include "dungeon/level/monster_spawn.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dir_step.h"
#include "shared/runtime_dispatch.h"
#include "shared/sound_stream_resource.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "slus/gpu_scratch_data.h"
#include "shared/record_ptrs.h"
#include "sdk/bzero.h"
#include "sdk/libc.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "dungeon/level.h"
#include "dungeon/level/room_count_data.h"
#include "shared/dungeon_image_buffer.h"
#include "dungeon/system/random.h"
#include "dungeon/system/random_range.h"
typedef struct {
    u8 resource_layout_id;
    u8 layout;
    u8 package_index;
    u8 table_index;
    u8 callback_list_id;
} FloorTrackConfiguration;
typedef SoundStreamResourceEntry floor_generate_isolated_80286684_Object;
/* Room indices joined by a generated corridor. */
typedef struct DungeonRoomLink {
    u8 from_room;
    u8 to_room;
} DungeonRoomLink;
#define CORRIDOR_BEND_MARGIN 4  /* cells kept free at both ends of a long run when the first bend is chosen */
#define CORRIDOR_HEIGHT_MASK 0xFFE0  /* whole floor steps in the integer half */
#define CORRIDOR_DIRECTION_MASK 6   /* only directions 0, 2, 4 and 6 */

/* Both corridor passes use the endpoints selected from the room edges. */
typedef struct CorridorEndpoint {
    s16 x;
    s16 y;
    u8 pad_04[2];
    s16 dir;
} CorridorEndpoint;
typedef u32 CoordPair __attribute__((aligned(2)));

/* One room of a floor layout. Its cells follow, four bytes each (column, row, kind, unused); a zero column and one
 * more byte end them, and the next room follows. A room of zero width ends the sequence; the entries behind it are the
 * floor markers and not cells. */
typedef struct FloorLayoutRoom {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
    u8 entries[0];
} FloorLayoutRoom;

/* A floor layout begins with two shifts. The cells stand between the rooms, so only the first room can be indexed. */
typedef struct FloorLayoutHeader {
    u16 shift_x;
    u16 shift_y;
    FloorLayoutRoom rooms[1];
} FloorLayoutHeader;

extern DungeonRoomEntry generation_region_cell_entries[][16];
#include "modules/control_cd.h"
struct CdReadCommand;
extern struct CdReadCommand *floor_layout_resource_descriptors[];
extern s16 floor_layout_loaded;
#include "dungeon/level/floor_object_sprite_sources.h"
#include "dungeon/system.h"
extern FloorTrackConfiguration floor_track_configuration_records[];
extern struct CdReadCommand *floor_track_resource_descriptors[];
extern u8 floor_resource_variant;
extern struct CdReadCommand *floor_variant_resource_descriptors[];
extern u8 floor_resource_buffer[];
#include "shared/audio_commands.h"
#include "slus.h"
extern s16 sound_stream_buffer_index;
#include "slus/data.h"
extern s32 generation_room_columns;
extern s32 generation_room_rows;
extern u16 generation_unflagged_room_count;
extern u8 generation_search_forward_limit;
extern s8 generation_search_turn_offsets[];
extern s32 generation_special_feature_placed;
extern DungeonGenerationCell generation_border_cell_base_alias[];
void clear_generation_cell_grid(void);
void mask_generation_cell_rect(s16 start_x, s16 start_y, s16 rect_width, s16 rect_height, u16 mask);
void clear_generation_cell_masks(void);
s16 find_first_nonzero_rectangle_field(s16 start_x, s16 start_y, s16 width, s16 height);
void fill_generation_cell_marks(s16 start_x, s16 y, s16 width, s32 height, u16 fill_value);
void compact_generation_regions(void);
void clear_generation_region_entries(void);
void append_generation_region_entry(s16 room_index, s16 x, s16 y, s16 kind);
void place_random_floor_elevators(void);
void initialize_grid_border_cells(void);
s16 check_room_connectivity(s16 region_id);
s16 count_unblocked_cells_in_generation_region(s16 entry_index);
s16 find_lowest_eligible_surface(s16 rect_index, s16 *out_x, s16 *out_y, s16 check_flags);
s16 find_unvisited_frontier_cell_in_room(s16 record_id, s16 *out_x, s16 *out_y, s32 search_mode);
s16 classify_directional_movement(s16 input_x, s16 input_y, s32 current_height, s16 direction);
void load_dungeon_layout(s16 layout_number);
s32 setup_dungeon_floor_encounters(void);
void load_floor_spawn_tables(s16 resource_index);
void mark_carried_kewne_as_first_visit(void);
s32 load_sound_stream_into_alternate_buffer(s16 object_index, s16 mode, s16 activate);
s16 load_dungeon_sound_effect_bank(s16 resource_index);
s32 try_add_second_tower_entry(s16 entry_index);
void hold_active_actor_for_scene(void);
void fill_inactive_interior_cells(s16 value);
s16 generate_floor_layout(void);
void reset_generation_link_scratch(void);
s16 search_outward_for_eligible_tile(s16 *facing, s32 origin_x, s32 origin_y, s8 *tiles, u8 *exits, s32 radius,
                  s32 filter_arg);
s32 has_generation_link_within_pair(s16 room_a, s16 room_b);
s16 connect_rooms_with_corridor(s16 src_dir, s16 dest_dir, s16 src_idx, s16 dest_idx, s8 *room_marks);
s32 carve_corridor_and_count_steps(CorridorEndpoint *start, CorridorEndpoint *dest, s16 choose_offsets, s16 *bend_offset_x, s16 *bend_offset_y);
s16 carve_corridor_toward_destination(CorridorEndpoint *start, CorridorEndpoint *dest, s16 choose_offsets, s16 *bend_offset_x, s16 *bend_offset_y,
                  Fixed1616 *corridor_height, s32 *height_step);
s16 choose_unblocked_cardinal_direction(s16 x, s16 y, s16 dir);
void pick_relative_room_edge_point(s16 side, s16 *out_x, s16 *out_y, DungeonRoom *room);
s32 is_value_within_inclusive_bounds(s16 value, s32 lower_bound, s16 upper_bound);
void generate_room_until_connected(DungeonRoom *region, s16 room_index);
void lower_blocked_tile_grid_in_room(DungeonRoom *rect, s32 room_index);
void place_monster_den_in_room(DungeonRoom *room, s32 unused);
void place_room_trap_records(DungeonRoom *rect, s32 room_index);
void scatter_floor_items_in_room(DungeonRoom *region, s32 unused);
void fill_region_with_random_patches(DungeonRoom *rect, s32 room_index);
void write_rectangular_border(s16 left_x, s16 top_y, s16 right_x, s16 bottom_y, s16 tile_value_base);
void clear_region_grid_rectangle(DungeonRoom *region);
void raise_floor_cell_one_step(DungeonGenerationCell *step_state, s32 unused_height);
void lower_floor_cell_one_step(DungeonGenerationCell *step_state, s16 unused_height);
s16 get_minimum_stepped_cell_value(s32 x, s32 y, s32 count, s16 x_step, s16 y_step);
void checker_floor_tiles_in_rooms(void);
extern s16 generation_room_link_count[];
extern DungeonRoomLink generation_room_link_pairs[];
extern s8 generation_blocked_direction_marks[];
extern s8 generation_search_side_marks_alias[];
void empty_floor_tile_hook(s32 x, s32 y, u16 *tile, s32 kind, s32 amount);

/* Values of DungeonGenerationCell.flags (corridors). */
enum GenerationCorridorMark {
    GEN_RECT_OUT_OF_BOUNDS = -1, /* Reject a rectangle touching or crossing the map boundary */
    GENERATION_FREE = 0, /* The cell carries no mark of a room or corridor */
    GENERATION_CORRIDOR_TAKEN = 1, /* The corridor builder marks each cell it crosses as taken */
};

/* Limits of the dungeon_rooms table during generation. */
enum DungeonRoomCapacity {
    DUNGEON_LAST_ROOM_SLOT = 0x23, /* Start the reverse clear at the last valid room index */
    DUNGEON_ROOM_CAPACITY = 0x24, /* Scan or clear every room record, including inactive slots */
};

/* Result of classify_directional_movement during the room connectivity walk. */
enum PathStepResult {
    PATH_BLOCKED = 0, /* Reject the step if the route is blocked, the floor is missing or the drop exceeds one step */
    PATH_STEP_DOWN = 1, /* Descend to a floor at most one height step below the current floor */
    PATH_LEVEL_OR_UP = 2, /* Proceed to a level or higher floor within reach of the probe */
};

/* The check_flags argument of find_lowest_eligible_surface controls the visit filter. */
enum RoomSampleFilter {
    ROOM_SAMPLE_ANY = 0, /* Consider every walkable floor regardless of its visit marks */
    ROOM_SAMPLE_FRONTIER = 1, /* Require a seen but unvisited tile in addition to a walkable floor */
};

/* The corridor builder propagates its retry result through generate_floor_layout. */
enum LayoutResult {
    LAYOUT_ACCEPT = 0, /* The corridor or floor pass finished without requesting another layout */
    LAYOUT_RETRY = 1, /* Discard this attempt and generate another layout */
};

/* build_dungeon_floor uses a nonzero track as a one-based configuration index. */
enum {
    FLOOR_TRACK_GENERATED = 0,
    FLOOR_TRACK_SUMMIT = 1,
    FLOOR_TRACK_SECOND_FLOOR = 2,
    FLOOR_TRACK_FIRST_FLOOR_BASE = 3,
    FLOOR_TRACK_FIRST_VISIT = 9
};

/* The activate argument determines which stream buffer stays current. */
enum FloorStreamMode {
    FLOOR_STREAM_PRELOAD = 0, /* Save and restore the current buffer while preparing the other one */
    FLOOR_STREAM_ACTIVATE = 1, /* Select the requested stream's markers and keep that buffer current */
};

/* Story floor checked for the special layout and the Second Tower entrance. */
enum StoryFloor {
    TOWER_SECOND_FLOOR = 2, /* The guided first visit ends here */
};

/* Return value of load_dungeon_sound_effect_bank. */
enum FloorBankResult {
    FLOOR_BANK_CURRENT = 0, /* The slot already holds the requested effect bank */
    FLOOR_BANK_RELOADED = 1, /* The bank was read from disc and its load has finished */
};

/* Indices into sound_effect_bank_descriptors requested by the floor stream loader. */
enum FloorEffectBank {
    FLOOR_EFFECT_BANK = 1, /* Check the dungeon effect bank before loading the alternate stream */
    FLOOR_EFFECT_BANK_EXTRA = 0xC, /* Load this additional effect bank when the dungeon bank changes */
};

/* Mask for the random starting height of a room or an empty grid cell. */
enum RoomHeightMask {
    ROOM_BASE_HEIGHT_MASK = 0x60, /* Choose one of four starting heights aligned to a floor step */
};

/* Corridor links remaining in flags, passed as tiles and room_marks. */
enum RoomLinkBudget {
    ROOM_LINK_EXHAUSTED = -1, /* A spent room blocks the search for a further connection */
    ROOM_LINK_EMPTY = 0, /* An empty cell can be passed over while searching for another room */
    ROOM_LINK_ONE_LEFT = 1, /* After a first link the room can still start another corridor */
    ROOM_LINK_BUDGET = 2, /* Give a placed room or corridor cell its full link allowance */
};

/* Stride between the two rows of generation_search_side_marks_alias. */
enum LinkSearchLayout {
    LINK_SEARCH_SIDE_STRIDE = 4, /* Reserve one mark per possible forward column for each side */
};

/* The rnd argument controls bend offsets in both corridor passes. */
enum CorridorBendMode {
    CORRIDOR_REUSE_BEND = 0, /* Use the saved bend offsets for the parallel side of the corridor */
    CORRIDOR_ROLL_BEND = 1, /* Choose and save random bend offsets for the first side */
};

/* Mask for the random addition to the area-based room feature size. */
enum RoomFeatureBonus {
    ROOM_FEATURE_BONUS_MASK = 7, /* Add up to seven to the size roll for a den, trap room or item room */
};

#endif
