#ifndef DUNGEON_LEVEL_H
#define DUNGEON_LEVEL_H
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/lifecycle.h"
#include "common.h"
#include "dungeon/level/tile_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void noop_bank_selector(s32 selector);
s32 find_first_free_floor_object_slot(void);
s16 classify_adjacent_tile_height(u32 direction_bits, ObjectPosition *position, SpriteFrameState *sprite,
                                  u32 source_height, s32 height_offset);
s16 can_push_adjacent_actor(ActorRecord *pusher, ActorRecord *actor, s16 tile_x, s16 tile_y,
                            s16 initial_height);
s16 find_floor_object_at_tile_and_height(s16 x, s16 y, s16 z);
s16 find_valid_nearby_position(ActorRecord *actor_cursor, s16 target_x, s16 target_y, s16 *out_x, s16 *out_y);
s32 is_neighbor_tile_blocked(s16 origin_x, s16 origin_y, s32 direction);

s16 select_floor_item_with_special_overrides(s8 *out_group, s8 *out_index, s32 unused, s32 skip_special);
void build_dungeon_floor(void);
struct TrackedSpriteEffect;
s32 draw_sprite_shadows(struct TrackedSpriteEffect *body, struct ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);

void draw_sprite_shadow(ObjectPosition *position, SpriteFrameState *sprite, s16 shadow_z, s32 depth_bias);

void update_frog_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

s32 place_floor_trap_at_tile(s16 x, s16 y, s16 z, s32 type_id, struct ObjectNodeHeader *attached_node);

void advance_actor_turn_fraction(struct ActorRecord *entity);
void advance_non_party_turn_fractions(struct ObjectNodeHeader *first_node);
void advance_party_turn_fractions(struct ObjectNodeHeader *first_node);

s32 run_floor_trap_effect(s32 handler_id, ActorRecord *actor, s32 slot_id, s8 ignores_luck);
void *take_lift_target_at_tile(ActorRecord *actor, s16 target_x, s16 target_y);
s16 move_actor_off_occupied_tile(SpriteFrameState *sprite, ActorRecord *actor);

s16 get_offset_map_cell_value_and_flags(s16 x, s16 y, s16 offset_index, u16 *flags);

void clear_slot_and_detach_entity(s32 slot_index);
s32 draw_active_sprite_parts_and_shadows(struct ActorRecord *unused_body, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite);

#include "shared/object_node.h"
void insert_node_before_primary_actor(ObjectNodeHeader *node);

s32 reveal_hidden_trap_in_direction(s32 origin_x, s32 origin_y, u32 direction, s16 ground_height);
void remove_floor_objects_at_tile(s16 x, s16 y);

extern void clear_dungeon_ground_items(void);

extern void clear_dungeon_object_entries(void);

void apply_tile_kind_flags_across_map(void);
s32 measure_distance_and_check_barong_catch(u32 direction_flags, ObjectPosition *origin, SpriteFrameState *sprite,
                                            u16 max_steps);

void clear_dungeon_room_flags(void);

/* take_lift_target_at_tile: the non-null result when no lift target node could be created. */
#define LIFT_TARGET_NOT_CREATED ((void *)1)

/* Floor generation state shared by the generator (generate.c) and the spawner (spawn.c). */
/* floor_loaded_content_flags: a list of a floor that comes from the disc ended with FLOOR_LIST_COMPLETE, not with 0 */
enum FloorContentFlags {
    FLOOR_ITEMS_COMPLETE = 0x2, /* nothing is added to the items of the list */
    FLOOR_OBJECTS_COMPLETE = 0x8, /* the same for traps and other objects */
};

#define FLOOR_LIST_COMPLETE 99
extern s32 floor_loaded_content_flags[];
extern u8 floor_species_pool[];
/* Nonzero: the next frame takes the view outline as computed, without easing toward it. */
extern u8 view_outline_snap_pending;
s16 get_surface_height_at_record(ObjectPosition *position);

/* run_floor_trap_effect returns the handler result that controls completion and callback restoration. */
enum TrapResult {
    TRAP_RESULT_KEEP_ACTION = -1, /* Finish trap handling without reinstalling the usual action callback */
    TRAP_RESULT_PENDING = 0, /* The trap goes on and control stays with it */
    TRAP_RESULT_RESTORE_CONTROL = 1, /* Finish the trap check and let the caller restore normal control */
};

/* The skip_special argument controls the use of floor-specific items. */
enum FloorSpecialPolicy {
    FLOOR_ALLOW_SPECIAL = 0, /* Check for a story item before falling back to weighted selection */
    FLOOR_SKIP_SPECIAL = 1, /* Draw a weighted item without using the floor's special selection */
};

/* Dimensions of the byte pool used to choose egg species. */
enum FloorSpeciesPool {
    FLOOR_SPECIES_POOL_MASK = 0x1F, /* Limit the random egg index to the species pool */
    FLOOR_SPECIES_POOL_SIZE = 0x20, /* Copy all species bytes from the spawn resource */
};

/* Result of move_actor_off_occupied_tile for the actor at the supplied sprite coordinates. */
enum OverlapResult {
    OVERLAP_NO_CHANGE = 0, /* No occupying target requires the actor to move */
    OVERLAP_RELOCATED = 1, /* The sprite takes a free tile nearby and the actor starts settling there */
    OVERLAP_NO_SPACE = 2, /* No nearby tile is free, so the caller starts a random warp */
};

/* The max_steps argument limits the tile probes in measure_distance_and_check_barong_catch. */
/* Probe this many tiles for an obstacle, occupant or Barong catch during a player throw */
#define PLAYER_THROW_SCAN_TILES 8

/* run_floor_trap_effect copies its final argument to trap_ignores_luck. */
enum TrapTriggerMode {
    /* Run a floor trigger with the ordinary luck checks and leave turn advancement to the caller */
    TRAP_TRIGGER_BY_STEP = 0,
    TRAP_TRIGGER_BY_ITEM = 1, /* Ignore luck for the item action and advance the turn if the trap succeeds */
};

#endif
