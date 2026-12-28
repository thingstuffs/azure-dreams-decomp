#ifndef TOWN_DEVKIT_OLD_MINIGAME_IMPORTS_H
#define TOWN_DEVKIT_OLD_MINIGAME_IMPORTS_H
/*
 * Imports of the stale casino, betting and collection-round minigame image in the TOWN file, built by an
 * older version of the compiler, and linked at the development-kit address 0x80526400. Nothing loads it in
 * the released game, and the same sectors sit unused in the Japanese TOWN file. Its absolute calls target the
 * memory map of the development kit (a development executable at 0x8003xxxx to 0x8007xxxx and an older town
 * engine linked high at 0x8023xxxx to 0x8025xxxx). In the released game those addresses are in the middle of
 * functions, in data or nothing, so no C body can own these names. Each import is declared once here, so
 * that the call keeps its bytes. In a name such as rand_80071494 the word is the current function that the
 * same calls of the released game reach, and the number is its address in that older build, not its address in
 * the released game. An import whose function is not known has the older address alone.
 * foreign-program: town 0x78B800-0x796000
 */
#include "common.h"

/* The line drawers use 512 depth buckets starting at +B0. Both advance the same cursor, rejecting packet ends past
 * buffer +0x108D4.
 * BUG: Once a frame's packets would pass the end of the storage the cursor becomes null. The next packet is then
 * written through that null cursor; the low 64 KB is mapped on the console, so the writes do not fault. */
typedef struct DevkitMinigameDrawBuffer {
    u8 pad_00[0xB0];
    u32 buckets[0x200];
    u8 pad_8B0[0x20];
    void *packet_cursor; /* next free packet, 0 when the next one would end past packets */
    u8 packets[0x10000];
} DevkitMinigameDrawBuffer;

/* Common base of the line drawers and the mini game routines in this image. Only the draw pointer and two button
 * samples are observed. */
typedef struct DevkitGameWork {
    DevkitMinigameDrawBuffer *draw_buffer;
    u8 pad_04[4];
    s32 buttons;
    u8 pad_0C[4];
    s32 pressed_buttons;
} DevkitGameWork;

extern DevkitGameWork devkit_game_work;

struct ObjectNodeHeader;
struct TownPlayerRecord;
struct ObjectPosition;
struct LitMeshSprite;
struct SpriteFrameState;

/* Imported declarations, one per address. */
void select_record_entry_and_value_80034A1C(void *, void *, s32);
void func_800351A8(s32, s32);
struct ObjectNodeHeader *allocate_flagged_object_node_800373DC(s32);
struct ObjectNodeHeader *allocate_list_node_800374FC(s32, void *);   /* now allocate_list_node at 0x8003FD64 */
void func_8003B0B8(void *format, ...);
s32 register_node_8003BC18(struct ObjectNodeHeader *node, s32 (*draw_callback)());
s32 project_sprite_chain_8003C558(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 draw_linked_lit_meshes_8003D588(void *body, struct ObjectPosition *position, struct LitMeshSprite *mesh);
s32 build_text_glyph_sprites_8005860C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 build_menu_line_tile_packets_8005888C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void advance_sprite_animation_and_textures_8003EA54(void *);
void clear_alternate_texture_regions_8003F75C(s32);
void load_default_object_palette_8003F8A8(s32);
void clear_resident_bit_80050BD8(s32);
void set_resident_bit_80050BFC(s32);
void func_80050D68(void *);
s32 service_script_controller_80052374(s32);
void format_decimal_field_space_padded_80058588(s32, s32, char *);
#ifndef AZ_FOREIGN_LOCAL_SD_CALL_80058F88
void SD_Call_80058F88(s32);   /* now SD_Call at 0x80053DA8 */
#endif
s32 func_8006AB90(s32);
s32 func_8006BC50(void *, void *, s32 *, s32 *);
void func_8006BFA0(void *, void *, void *, void *, void *, s32);
u32 func_8006D9DC(s32, s32, s32, s32);
void func_8006DBBC(void *, s32);
void func_8006DD38(void *);
void func_8006DD4C(void *);
void func_8006E590(s32);
struct RECT;
void LoadImage_8006E854(struct RECT *, u8 *);
void StoreImage_8006E8B8(struct RECT *, void *);
void func_8006E91C(void *, s32, s32);
void func_8006F49C(void *, s32, s32, s32, s32);
s32 strlen_80071424(char *);   /* now strlen at 0x80069E98 */
#ifndef AZ_FOREIGN_LOCAL_RAND_80071494
s32 rand_80071494(void);   /* now rand at 0x80069EF8 */
#endif
struct ObjectNodeHeader *create_floating_number_widget_80232868(struct ObjectNodeHeader *owner, s32 x, s32 y);
void set_advance_inner_value_callback_80232A08(struct ObjectNodeHeader *object);
#ifndef AZ_FOREIGN_LOCAL_FUNC_8023FA58
void func_8023FA58(void *, void *, void *);
#endif
void func_8023FAE8(void *, void *, void *);
void unlink_scene_list_node_8023FB18(void *);
s32 offset_boxes_overlap_80240810(void *, void *, void *, void *);
void update_actor_with_interaction_state_802430A8(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void update_actor_movement_and_interaction_80243200(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void update_actor_position_and_interaction_802434B0(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void update_actor_interaction_actions_80243A38(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_town_context_action_802441A4(void);
void stop_scene_player_and_defer_action_setup_80244588(void);
void apply_global_scene_value_802445FC(u8 **entries);
void initialize_scene_action_record_80244660(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void add_motion_deltas_to_position_80245C10(void *);
void invoke_object_state_callback_802483B8(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_global_player_object_8024A884(void);
void func_8024A900(void);
s32 test_three_axis_box_overlap_80252550(void *, void *);
s32 rsin_8006A3A4(s32);
s32 rcos_8006A470(s32);
/* --- end of imports --- */

extern u16 hud_indicator_win_flags[]; /* the win flag each indicator kind blinks for */
#endif
