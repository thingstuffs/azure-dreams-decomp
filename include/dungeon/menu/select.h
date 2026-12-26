#ifndef DUNGEON_OVL_1829800_H
#define DUNGEON_OVL_1829800_H
#include "common.h"
#include "engine/node.h"
#include "slus.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "dungeon/menu.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "shared/tile_object.h"
#include "dungeon/system.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"







/* Move the position toward the selected target and update the blink flag. */


/* Allocates an object and initializes its sprite and user data. */



/* Body of the selection menu node (update_selection_menu_animation; render_three_by_three_terrain_grid draws it):
 * the objects the controller allocates for it, then its state halfwords. */
typedef struct Objects {
    u8 pad0[8];
    ObjectNodeHeader *main; /* the directional fade object's node */
    ObjectNodeHeader *extra[2]; /* the two side preview objects' nodes */
    ObjectNodeHeader *sprite; /* the blink sprite's node (create_selection_blink_sprite) */
    u8 pad_18[0x4];
    s16 state;
    s16 target_angle_z;
    s16 requested_angle_z;
    s16 move_ticks_left;
    s16 turn_ticks_left;
    s16 selected_slot;
} Objects;

/* Body of the selection blink sprite node: the menu it follows and the ticks left of its move. */
typedef struct SelectionBlinkBody {
    Objects *owner;
    u8 pad_04[0x6];
    s16 move_ticks;
} SelectionBlinkBody;



/* Body of the main sprite node, linked to the selection menu at +0x58. */
typedef struct DirectionalPreview {
    /* PAD: Bytes 0x00-0x45, 0x48-0x57, 0x5C-0x71 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x46];
    s16 direction;
    u8 pad_48[0x10];
    Objects *owner;
    u8 pad_5C[0x16];
    s8 phase;
    s8 fade_ticks;
} DirectionalPreview;

/* A familiar's own actor record while the direction menu shows it. It is out of the actor list, so the two list
 * links hold the menu and the saved update callback; the other members stand where ActorRecord has them. */
typedef struct SelectionPreview {
    u8 pad_00[0x14];
    u32 flags14;
    u8 pad_18[0x12];
    s16 facing; /* the selected familiar turns one direction step per blink tick */
    u8 pad_2C[0x2C];
    Objects *owner;
    void (*draw)(void *, void *, void *, void *); /* the actor's own update callback, saved by the selection setup */
    u8 pad_60[0xA];
    s16 slot;
    u8 pad_6C[0x6];
    s8 phase;
    s8 fade_ticks;
    u8 pad_74[0x14];
    s16 ground_height;
    u8 pad_8A[0x8];
    s16 height;
    u8 pad_94[0x2];
    s16 move_ticks;
    u8 pad_98[0x5];
    s8 fall_ticks;
} SelectionPreview;

typedef MonsterFactory SpawnFunc;

typedef struct SelectionController {
    Objects *menu;
    struct MenuFadeRect *shade; /* body of the shade node the controller allocates (update_selection_menu_shade) */
    u8 pad_08[0x14];
    s16 state;
    u8 pad_1E[0x8];
    s16 selected;
} SelectionController;

/* Initializes child objects and copies source entities, or requests their shutdown. */

/* Initializes an effect, fades its color in and out, and flags completion. */

/* Initializes an available object with the supplied value and sets up shared state. */

typedef struct {
    s16 pad0;
    s16 x;
    s16 pad1;
    s16 y;
    s16 pad2;
    s16 z;
} ViewPosition;

typedef struct {
    u8 pad0[0xC];
    u8 color[3];
    u8 pad1[7];
    u16 rotation[3];
    u16 width;
    u16 height;
} RenderParams;


typedef struct {
    u16 i0;
    u16 i1;
    u16 i2;
    u16 i3;
    s32 a;
    s32 b;
    u16 tex;
    u16 u2;
    u16 u3;
    u16 flags;
} Face;

typedef struct {
    u16 x;
    s16 y;
    u16 w;
    u16 pad;
} Vert;

typedef struct {
    u16 idx;
    s16 bias; /* taken off the height of the four corners; the centre cell gets -2 with the familiar on it */
    u16 pad;
} MenuMeshCell;


typedef struct {
    u8 pad0[0x20];
    u32 *ot;
    u8 pad1[0xC];
    s32 view_w;
    s32 view_h;
    s32 view_mid;
    u8 pad2[4];
    s32 eye[3];
    u8 pad3[4];
    u8 matrix[0x20];
    SVECTOR vertices[4];
    s32 out0;
    s32 out1;
    u8 pad8[0x28];
    s32 depth;
    s32 depth_base;
    u8 pad9[0x28];
    s32 projected_origin;
    u8 pad_F4[0x20];
    s32 facing;
    u8 pad10[0x24];
    s32 clear;
} DungeonMenuTerrainScratch;

/* Render a 3x3 grid of terrain faces and its associated objects. */

/* Sets the scratchpad offset to the negated global coordinates before forwarding the call. */

/* Queues four shaded quadrants and a draw-mode packet for each linked rectangle. */

ObjectNodeHeader *create_selection_blink_sprite(Objects *owner);
void update_selection_menu_animation(Objects *menu_in, ObjectPosition *position, SpriteFrameState *sprite);
void update_directional_object_fade(DirectionalPreview *state_arg, ObjectPosition *motion, SpriteFrameState *sprite);
void update_preview_monster_fade(SelectionPreview *object_arg, ObjectPosition *position_arg, SpriteFrameState *sprite_arg);
void update_selection_menu_controller(SelectionController *owner);
/* Work shared by the fade controller and its four-quadrant draw callback. */
typedef struct MenuFadeRect {
    s16 x;
    s16 y;
    s16 extent_x;
    s16 extent_y;
    SpriteColor color;
    s16 frames_left;
    s16 state;
} MenuFadeRect;

void update_selection_menu_shade(MenuFadeRect *effect, ObjectPosition *position);
s32 render_three_by_three_terrain_grid(Objects *objects, ViewPosition *view_position, RenderParams *render_params);
void render_camera_facing_sprite(ObjectPosition *position, SpriteFrameState *sprite, s16 call_mode, s32 call_extra);
s32 queue_four_shaded_quadrants(MenuFadeRect *rect_arg, ObjectPosition *position);

#include "engine/graphics/sprite_animation.h"
#include "shared/sprite_source.h"
#include "slus/menu_effect_sprite_entries.h"
#include "sdk/libgpu.h"

#include "engine/texture.h"
struct ObjectNodeHeader;
extern s16 selection_menu_closing;
extern u8 player_camera_reset_frames[];
#include "engine/cd.h"
extern void func_80042640(void *, s16);
struct ActorRecord;

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/effect/tracked_sprite.h"
extern char familiar_position_prompt_text[];
extern MenuMeshCell menu_mesh_cells[];
#include "sdk/libgte.h"
#include "dungeon/item.h"
extern s32 func_800656C0();
extern s16 selection_blink_timer[5];
extern s16 selection_blink_target[5];
extern s16 selection_animation_counters[5];
#include "engine/node/registration.h"
#endif
