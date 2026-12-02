#ifndef TOWN_SCENE_OBJECT_H
#define TOWN_SCENE_OBJECT_H

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/map/variant_data.h"


/* A zero header address terminates the scene's CD header lookup table. */
typedef struct TownCdHeaderEntry {
    s32 key;
    u32 header_address;
} TownCdHeaderEntry;

extern TownCdHeaderEntry scene_object_image_data[];

struct TownCollectionText;

/* tick_timed_object_and_mark_complete.c */
void tick_timed_object_and_mark_complete(struct TownCollectionText *entry);

void initialize_scene_slot_thirteen(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void initialize_scene_slot_forty_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void initialize_scene_slot_ten(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

typedef struct FallingObjectState {
    u8 pad_00[0x4C];
    s8 mode;
    s8 phase;
    u8 pad_4E[2];
    void *callback;
    u8 pad_54[0x18];
    s16 timer;
} FallingObjectState;

typedef union SpriteSixNodeView {
    TownObjectRecord *state;
    ObjectNodeHeader *header;
} SpriteSixNodeView;

typedef union SpriteSixRender {
    SpriteFrameState sprite;
    struct {
        u8 pad_00[8];
        s32 object_id;
    } record;
} SpriteSixRender;

void init_lit_mesh_sprite(TownObjectRecord *state, ObjectPosition *position, LitMeshSprite *mesh);

/* Callback entry points. */
void update_panel_aggregate_value(struct TownCollectionText *entry);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void unlink_scene_list_node(TownObjectRecord *node);

void create_value_object(s16 object_value);

void build_object_set_and_select_lists(s32 *records, void *ost_w, void *osel_w);
void build_object_set_and_select_lists_rev_b(s32 *entries, s32 ost_w, s32 *osel_w);

void init_runtime_pointers_from_shared_buffer(void);

s32 check_object_callback_returns_two(void);

struct SceneCollider;
struct TownSceneListNode;
s32 append_scene_list_node(struct TownSceneListNode *node);

extern s32 D_80018BEC;
extern s32 D_80018FEC;
extern s32 *D_800190D8;
extern s32 D_80019A74;
extern u8 D_8052FF84[];
extern s16 D_80530000[];
extern char *collection_header_label_ptrs_tail[];
extern u8 D_805300DC[];
extern u8 D_80530184[];
extern s32 falling_object_settled_sprite_sources[4];

extern s16 D_800133A0;
extern u8 D_802430A8[12];
extern u8 D_80243200[12];
extern u8 D_802434B0[12];
extern u8 colored_object_sprite_frames[];
extern s32 D_80284434[];
extern u8 D_80288EE0[];
extern u8 collection_actor_walk_frames[12];
extern u8 D_80289334[12];
extern u8 collection_actor_stop_frames[12];
extern u8 D_802893C4[12];
extern u8 collection_actor_fadeout_frames[12];
extern u8 collection_actor_round_end_frames[12];
extern u8 collection_actor_launch_frames[12];
extern u8 D_8028954C[12];
extern u8 rising_score_sprite_source[];
extern s32 collection_actor_target_z_offset[3];
extern s16 D_80530666[];
extern u8 collection_center_image_data[];
extern s16 D_805306D6[];
extern char collection_total_score_text[4];
extern u8 cdhd_count_label[];
extern u8 object_count_trace_format[];
extern u8 object_select_count_expression_label[];
extern u8 object_set_count_expression_label[];
extern s16 repeat_entry_source_flag_id;
extern s32 rev_b_keyed_entry_table;
extern s32 D_80016FCC;
extern u32 scene_object_select_list[];
extern u8 D_8001DCD0;
extern u8 D_80527250[];
extern u8 D_80527D5C[];
extern u8 D_805286B8[];
extern u8 D_80528B94[];
extern u8 D_80529080[12];
extern u8 D_8052A0A4[];
extern u8 D_8052AE20[];
extern u8 D_8052B5A4[];
extern u8 D_8052BAAC[];
extern u8 D_8052BB00[];
extern u8 D_8052BB98[];
extern u8 D_8052D4B8[];
extern u8 D_8052DE94[];
extern u8 D_8052DF68[];
extern u8 D_8052E1E0[];
extern u8 D_8052F210[];
extern u8 D_8052FEDC[];

extern TownSpawnEntry scene_object_set_work_buffer[];
extern u8 cdhd_count_second_label[0x10];
extern u8 object_count_trace_second_format[0x10];
extern u8 object_select_count_expression_second_label[0x10];
extern u8 object_set_count_expression_second_label[0x10];

#endif
