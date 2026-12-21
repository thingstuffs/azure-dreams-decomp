#ifndef DUNGEON_OVL_1829800_H
#define DUNGEON_OVL_1829800_H
#include "common.h"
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
    s16 unk_1C;
    s16 unk_1E;
    u16 unk_20;
    s16 unk_22;
    s16 unk_24;
    s16 unk_26;
} Objects;

/* Body of the selection blink sprite node: the menu it follows and the ticks left of its move. */
typedef struct SelectionBlinkBody {
    Objects *owner;
    u8 pad_04[0x6];
    s16 move_ticks;
} SelectionBlinkBody;

typedef struct S_8002520C_17 {
    u8 pad_00[0xC];
    void * unk_0C;
    u8 pad_10[0x1490];
    s32 unk_14A0;
} S_8002520C_17;   /* slot_a2 in func_8002520C */


typedef struct S_8002520C_19 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_8002520C_19;   /* slot_a3 in func_8002520C */


typedef struct S_8002520C_21 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_8002520C_21;   /* (s32 *) slot_v0 in func_8002520C */

/* Body of the main sprite node, linked to the selection menu at +0x58. */
typedef struct DirectionalPreview {
    u8 pad_00[0x46];
    s16 direction;
    u8 pad_48[0x10];
    Objects *owner;
    u8 pad_5C[0x16];
    s8 phase;
    s8 fade_ticks;
} DirectionalPreview;

/* Once detached from the actor list, the preview reuses the links for its menu
 * and saved update callback. The preview passes its body in both actor slots. */
typedef struct SelectionPreview {
    u8 pad_00[0x14];
    u32 flags14;
    u8 pad_18[0x12];
    s16 draw_scale;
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

typedef struct S_80026190_15 {
    u8 pad_00[0x14A0];
    /* UNION: update_selection_menu_controller reads the flag word through the volatile member (s), stores
     * the updated value through the plain member (u) and, when the child holds a second sprite, stores it
     * again through the volatile member - three accesses of the one word behind flag_page. Byte trial: with
     * the word declared volatile alone, or plain alone, the unit compiles differently. */
    union { volatile s32 s; s32 u; } unk_14A0;   /* accessed as both */
} S_80026190_15;   /* flag_page in func_80026190 */


typedef struct S_80026190_17 {
    u8 pad_00[0x13];
    u8 unk_13;
    s32 unk_14;
    u8 pad_18[0x4];
    s32 unk_1C;
    u8 pad_20[0x5];
    s8 unk_25;
    u8 pad_26[0x32];
    void * unk_58;
    s32 unk_5C;
    u8 pad_60[0xA];
    s16 unk_6A;
    u8 pad_6C[0x1B];
    u8 unk_87;
    s16 unk_88;
} S_80026190_17;   /* work in func_80026190 */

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
    u16 bias;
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
    PackedQuadVertex vertices[4];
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
void update_selection_menu_animation(Objects *menu_in, ObjectPosition *motion_in, SpriteFrameState *appearance_in);
void update_directional_object_fade(DirectionalPreview *state_arg, ObjectPosition *buffer, SpriteFrameState *obj);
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

void update_selection_menu_shade(MenuFadeRect *effect, ObjectPosition *control);
s32 render_three_by_three_terrain_grid(Objects *objects, ViewPosition *view_position, RenderParams *render_params);
void render_camera_facing_sprite(ObjectPosition *position, SpriteFrameState *sprite, s16 call_mode, s32 call_extra);
s32 queue_four_shaded_quadrants(MenuFadeRect *rect_arg, ObjectPosition *owner_arg);

extern void advance_sprite_animation_and_textures(void *, s16, void *, void *);
#include "shared/sprite_source.h"
#include "slus/menu_effect_sprite_entries.h"
#include "sdk/libgpu.h"

#include "engine/texture.h"
struct ObjectNodeHeader;
extern void step_actor_animation(SpriteFrameState *entity, s32 slot_index);
extern s16 selection_menu_closing;
extern u8 player_camera_reset_frames[];
#include "engine/cd.h"
extern void func_80042640(void *, s16);
extern void copy_entity_record(void *, void *);
extern s32 get_entity_class(ActorRecord *);
struct ActorRecord;
extern void set_troll_spawn_variant_code(struct ActorRecord *);
extern void unlink_node(void *);
extern void enqueue_script_message_command(void);

#include "dungeon/level/unlink_entity_node_api.h"
extern void update_map_cell_flags_with_item_limit(u8, u8, s32);
#include "dungeon/effect/tracked_sprite.h"
void set_message_mode(int value);
void call_message_mode_handler(void);
void submit_script_with_registered_context(const void *context);
extern u8 familiar_position_prompt_text[];
extern MenuMeshCell menu_mesh_cells[];
extern s16 D_8002713A[];
extern s8 scene_geometry[];
#include "sdk/libgte.h"
#include "dungeon/item.h"
extern s32 func_800656C0();
extern void project_sprite_commands(void *context, struct ObjectPosition *position, struct SpriteFrameState *sprite, s16 depth_bias);
void draw_sprite_clipped(void *context, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
extern s16 selection_blink_timer[5];
extern s16 selection_blink_target[5];
extern s16 selection_animation_counters[5];
s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */
#endif
