#ifndef DUNGEON_SPELL_MT_BURN_H
#define DUNGEON_SPELL_MT_BURN_H
#include "engine/scene.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"
#include "dungeon/effect/particle/terrain_tile_quad.h"
struct SpriteFrameState;
#include "common.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/scratchpad.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "modules/dungeon_draw_chain.h"
#include "shared/tile_object.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/slus_callbacks.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/lit_mesh.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item/position.h"
#include "sdk/libgte.h"
/* Body of one of the nine flashes that fly to the actor: the target point, the smoothed position and one
 * countdown per phase. The flash with trail index 0 creates the tile grid. */
typedef struct FlashTransitionBody {
    /* PAD: Bytes 0x00-0x2F, 0x36-0x37, 0x3E-0x47, 0x4A-0x4B, 0x4E-0x4F, 0x52-0x53 keep the body layout.
     * Nothing uses them after the node is cleared. Nine objects were observed from creation to removal. */
    u8 pad_00[0x30];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_36[2];
    s16 x;
    s16 y;
    s16 z;
    u8 pad_3E[0xA];
    s16 phase;
    u8 pad_4A[2];
    s16 ticks_left;
    u8 pad_4E[2];
    s16 grid_delay;
    u8 pad_52[2];
    s16 trail_index;
} FlashTransitionBody;
/* Body of the seven by seven tile grid: the drawer sets the texture bytes of the one part for every tile, and
 * the update counts the height steps and then the removal delay. */
typedef struct TileGridBody {
    SpritePartTexture part;
    /* PAD: Bytes 0x0C-0x47, 0x4A-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_0C[0x3C];
    s16 phase;
    u8 pad_4A[2];
    u16 ticks_left;
} TileGridBody;
/* The settling tile creator fills this node body and installs its shaking callback. */
typedef struct SettlingTileMeshBody {
    /* PAD: Bytes 0x00-0x37, 0x3E-0x47, 0x4A-0x4B, 0x4E-0x5F keep the body layout.
     * Nothing uses them after the node is cleared. Observed in a running object, made by a direct call. */
    u8 pad_00[0x38];
    s16 world_x;
    s16 world_y;
    s16 height;
    u8 pad_3E[0xA];
    s16 phase;
    u8 pad_4A[2];
    s16 ticks_left;
    u8 pad_4E[0x12];
    s16 height_offset;
    s16 starting_height;
} SettlingTileMeshBody;
void update_mt_burn_spell(SevenBySevenTileSpellBody *body);
struct BrighteningFadeBody;
void update_brightening_fading_effect(struct BrighteningFadeBody *effect, ObjectPosition *position,
                                      SpriteFrameState *sprite);
struct BrighteningFadeBody *create_brightening_fading_effect(ObjectPosition *origin, ActorRecord *source_body);
void update_shaking_tile_mesh(SettlingTileMeshBody *body, ObjectPosition *motion);
struct ObjectNodeHeader *create_settling_tile_object(s16 world_x, s16 world_y, s16 world_z, s16 height_offset);
void animate_tile_heights_and_attack_actors(TileGridBody *body, ObjectPosition *origin);
void project_height_grid_object_quad(SpritePartTexture *unused_tile_part, ObjectPosition *origin,
                                     struct SpriteFrameState *sprite, s16 tile_x, s16 tile_y);
s32 draw_seven_by_seven_tile_grid(TileGridBody *body, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_animated_tile_grid(s16 x, s16 y, s16 z);
struct BallisticTileFragmentBody;
void update_ballistic_fading_effect(struct BallisticTileFragmentBody *body, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void draw_depth_biased_textured_quad(struct BallisticTileFragmentBody *unused, ObjectPosition *position,
                                     SpriteFrameState *sprite, s16 depth_bias);
void spawn_ballistic_tile_fragment_particle(s16 x, s16 y, s16 z, s16 tile_col, s16 tile_row);
void save_tile_surfaces_and_hold_actors(s32 input_x, s32 center_y);
void restore_saved_map_tile_region(void);
struct LitMeshFace *select_containing_cell_surface(s32 world_x, s32 world_y, s16 min_height);
void draw_buffered_textured_quad_pair(struct RECT *cell_rect, LitMeshFace *face);
void build_shaded_textured_quad(s32 y_offset, struct RECT *cell_rect, LitMeshFace *source_face, u32 *ordering_table);
void update_rotating_fading_tile_quad(TerrainTileQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite);
s32 project_and_queue_semitransparent_quad(TerrainTileQuadBody *quad, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite);
void create_terrain_tile_quad(s16 tile_x, s16 tile_y, ObjectPosition *origin);
void update_flash_trail_and_start_tile_grid(FlashTransitionBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite);
struct ObjectNodeHeader *create_flash_trail_sprites(ObjectPosition *position);
extern s16 terrain_effect_update_count;
extern ActorRecord *bright_effect_source_actor;
extern ActorRecord *bright_effect_attacker_actor;
extern struct DungeonParameters brightening_effect_ellipse_data;
extern s16 terrain_effect_height_grid[8][8];
/* The Mt Burn tile grid is centered on the same tile for drawing, damage and map restoration. */
enum MtBurnGridGeometry {
    MT_BURN_CENTER_TILE = 3, /* Offset grid coordinates by the middle tile index on each axis */
    MT_BURN_LAST_TILE = 6, /* Use the last active tile index when clearing rows and shortening texture edges */
    MT_BURN_GRID_SIDE = 7, /* Cover this many tiles per side in the affected region */
    MT_BURN_ROW_STRIDE = 8, /* Step over the padding at the end of each row of saved heights or faces */
};

extern LitMeshFace *terrain_effect_cell_surfaces[MT_BURN_GRID_SIDE][MT_BURN_ROW_STRIDE];
extern s32 brightening_effect_fade_tick;
extern s16 brightening_effect_quad_refs;
extern u8 bright_effect_power_bonus;
extern s32 bright_effect_sprite_source;
extern u16 bright_effect_height_samples[];
extern u8 bright_effect_center_column[9];
extern u8 bright_effect_center_row[9];
struct ObjectPosition;
#include "sdk/libgte_matrix.h"
#include "dungeon/level/tile_flags.h"
#include "sdk/libgpu.h"
#endif
