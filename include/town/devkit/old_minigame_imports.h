#ifndef TOWN_DEVKIT_OLD_MINIGAME_IMPORTS_H
#define TOWN_DEVKIT_OLD_MINIGAME_IMPORTS_H
/*
 * Imports of the stale casino, betting and collection-round minigame image in the TOWN file, built by an
 * older version of the compiler, and linked at the development-kit address 0x80526400. Nothing loads it in
 * the released game, and the same sectors sit unused in the Japanese TOWN file. Its absolute calls target the
 * memory map of the development kit (a development executable at 0x8003xxxx to 0x8007xxxx and an older town
 * engine linked high at 0x8023xxxx to 0x8025xxxx). In the released game those addresses are in the middle of
 * functions, in data or nothing, so no C body can own these names. Each import is declared once here, so
 * that the call keeps its bytes. The prefix old_minigame_ marks a routine of that older build, because the image
 * was linked against it; the word after the prefix is the function that the same calls of the released game
 * reach. The comment beside a declaration gives the address in the older build and, after "now", the one in the
 * released game. An import whose function is not known has the older address alone.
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

struct FlatLinePacket;
struct CollisionBounds;
struct ObjectNodeHeader;
struct DR_MODE;
struct TownPlayerRecord;
struct ObjectPosition;
struct GradientLinePacket;
struct LitMeshSprite;
struct SpriteFrameState;

/* Imported declarations, one per address. */
void old_minigame_select_sprite_source_entry(struct SpriteFrameState *sprite, void *, s32); /* 0x80034A1C */
void old_minigame_set_packed_2bit_flag(s32, s32); /* 0x800351A8 */
struct ObjectNodeHeader *old_minigame_allocate_flagged_object_node(s32); /* 0x800373DC */
struct ObjectNodeHeader *old_minigame_allocate_list_node(s32, void *); /* 0x800374FC, now 0x8003FD64 */
void func_8003B0B8(void *format, ...);
s32 old_minigame_register_node(struct ObjectNodeHeader *node, s32 (*draw_callback)()); /* 0x8003BC18 */
/* 0x8003C558 */
s32 old_minigame_project_sprite_chain(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* 0x8003D588 */
s32 old_minigame_draw_linked_lit_meshes(void *body, struct ObjectPosition *position, struct LitMeshSprite *mesh);
/* 0x8005860C */
s32 old_minigame_build_text_glyph_sprites(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* 0x8005888C */
s32 old_minigame_build_menu_line_tile_packets(void *body, struct ObjectPosition *position,
                                              struct SpriteFrameState *sprite);
void old_minigame_advance_sprite_animation_and_textures(struct SpriteFrameState *sprite); /* 0x8003EA54 */
void old_minigame_clear_alternate_texture_regions(s32); /* 0x8003F75C */
void old_minigame_load_default_object_palette(s32); /* 0x8003F8A8 */
void old_minigame_clear_resident_bit(s32); /* 0x80050BD8 */
void old_minigame_set_resident_bit(s32); /* 0x80050BFC */
void old_minigame_unlink_node_if_registered(void *); /* 0x80050D68 */
s32 old_minigame_is_runtime_script_or_map_change_pending(s32); /* 0x80052374 */
void old_minigame_format_decimal_field_space_padded(s32, s32, char *); /* 0x80058588 */
#ifndef AZ_FOREIGN_LOCAL_OLD_MINIGAME_SD_CALL
void old_minigame_SD_Call(s32); /* 0x80058F88, now 0x80053DA8 */
#endif
s32 old_minigame_SquareRoot0(s32); /* 0x8006AB90 */
s32 old_minigame_RotTransPers(void *, void *, s32 *, s32 *); /* 0x8006BC50 */
void old_minigame_RotTransPersN(void *, void *, void *, void *, void *, s32); /* 0x8006BFA0 */
u32 old_minigame_GetTPage(s32, s32, s32, s32); /* 0x8006D9DC */
void old_minigame_SetSemiTrans(void *, s32); /* 0x8006DBBC */
void old_minigame_SetLineF2(struct FlatLinePacket *line); /* 0x8006DD38 */
void old_minigame_SetLineG2(struct GradientLinePacket *line); /* 0x8006DD4C */
void old_minigame_DrawSync(s32); /* 0x8006E590 */
struct RECT;
void old_minigame_LoadImage(struct RECT *, u8 *); /* 0x8006E854 */
void old_minigame_StoreImage(struct RECT *, void *); /* 0x8006E8B8 */
void old_minigame_MoveImage(struct RECT *source, s32, s32); /* 0x8006E91C */
void old_minigame_SetDrawMode(struct DR_MODE *mode, s32, s32, s32, s32); /* 0x8006F49C */
s32 old_minigame_strlen(char *); /* 0x80071424, now 0x80069E98 */
#ifndef AZ_FOREIGN_LOCAL_OLD_MINIGAME_RAND
s32 old_minigame_rand(void); /* 0x80071494, now 0x80069EF8 */
#endif
/* 0x80232868 */
struct ObjectNodeHeader *old_minigame_create_floating_number_widget(struct ObjectNodeHeader *owner, s32 x, s32 y);
void old_minigame_start_money_panel_exit(struct ObjectNodeHeader *object); /* 0x80232A08 */
#ifndef AZ_FOREIGN_LOCAL_FUNC_8023FA58
void old_minigame_init_scene_collider(void *, void *, void *);
#endif
void old_minigame_init_scene_node_mode_2(void *, void *, void *);
struct SceneCollider;
void old_minigame_unlink_scene_list_node(struct SceneCollider *node); /* 0x8023FB18 */
s32 old_minigame_offset_boxes_overlap(struct CollisionBounds *pickup_bounds, struct ObjectPosition *pickup,
                                      struct CollisionBounds *player_bounds, struct ObjectPosition *player); /* 0x80240810 */
/* 0x802430A8 */
void old_minigame_update_actor_with_interaction_state(struct TownPlayerRecord *player,
                                                      struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* 0x80243200 */
void old_minigame_update_actor_movement_and_interaction(struct TownPlayerRecord *player,
                                                        struct ObjectPosition *position,
                                                        struct SpriteFrameState *sprite);
/* 0x802434B0 */
void old_minigame_update_actor_position_and_interaction(struct TownPlayerRecord *player,
                                                        struct ObjectPosition *position,
                                                        struct SpriteFrameState *sprite);
/* 0x80243A38 */
void old_minigame_update_actor_interaction_actions(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                                   struct SpriteFrameState *sprite);
void old_minigame_return_town_player_to_standing(void); /* 0x802441A4 */
void old_minigame_stop_scene_player_and_defer_action_setup(void); /* 0x80244588 */
void old_minigame_set_player_direction_frames(u8 **entries); /* 0x802445FC */
/* 0x80244660 */
void old_minigame_start_player_standing(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
void old_minigame_add_motion_deltas_to_position(struct ObjectPosition *position); /* 0x80245C10 */
/* 0x802483B8 */
void old_minigame_invoke_object_state_callback(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                               struct SpriteFrameState *sprite);
void old_minigame_initialize_global_player_object(void); /* 0x8024A884 */
void old_minigame_stop_player_and_return_to_standing(void); /* 0x8024A900 */
s32 old_minigame_test_three_axis_box_overlap(struct CollisionBounds *box, struct ObjectPosition *position); /* 0x80252550 */
s32 old_minigame_rsin(s32); /* 0x8006A3A4 */
s32 old_minigame_rcos(s32); /* 0x8006A470 */
/* --- end of imports --- */

extern u16 hud_indicator_win_flags[]; /* the win flag each indicator kind blinks for */
#endif
