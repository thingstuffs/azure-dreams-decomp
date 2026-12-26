#ifndef TOWN_SCENE_OBJECT_H
#define TOWN_SCENE_OBJECT_H

#include "common.h"
#include "shared/town_object.h"
#include "shared/resident_resources.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/map/variant_data.h"

/* Square-scene choice records. Consumers index 16-byte entries, call the
 * predicate at +0, call the text selector at +4, and read the flag at +12. */
typedef struct SceneObjectSet SquareSceneEntry;
typedef s32 (*TownChoicePredicate)(SquareSceneEntry *, s32);
typedef void *(*TownChoiceText)(SquareSceneEntry *, s32, s32);
/* The choice stores a pointer to a prepared data block or a live scene record. */
typedef void *TownChoiceData;
typedef struct {
    TownChoicePredicate predicate;
    TownChoiceText text;
    TownChoiceData value;
    s16 script_flag;
    s16 reserved;
} SceneChoice;

/* One flag-dependency row of an object set (8 bytes): each row names a source flag, a flag to clear and a flag to set
 * when the source is on. process_town_records walks the rows; resolve_entry_flag and apply_entry_position read them
 * by the selector of a position entry.
 * The images built with the older compiler hold an earlier version of these routines, and there the same member of the
 * object set points to pairs (FlagTestTargetPair16). clear_listed_flag_pairs, process_flag_test_record,
 * query_entry_flag_by_key and run_flag_test_callbacks belong to them; nothing in the record tells the two apart. */
typedef struct TownFlagDependency {
    s16 source_flag;
    s16 clear_flag;
    s16 target_flag;
    u8 pad_06[2];
} TownFlagDependency;

struct CdReadDescriptor;
/* The parts of SceneObjectSet.flags. Group and bank lie within the key. */
enum SceneObjectSetBits {
    OBJECT_SET_CHOICE_MASK = 0xFF, /* the selected choice */
    OBJECT_SET_HIDDEN_SHIFT = 15,
    OBJECT_SET_HIDDEN = 0x8000,    /* hidden from the select lists */
    OBJECT_SET_BANK_SHIFT = 23,    /* one bit */
    OBJECT_SET_GROUP_SHIFT = 24,
    OBJECT_SET_GROUP_MASK = 0x3F,  /* after the shift */
    OBJECT_SET_KEY_MASK = 0x3FFF0000 /* what find_masked_record_and_initialize compares */
};

/* One 0x1C-byte row of the scene's object-set table. The table is retail data in each scene image; a zero first
 * word ends it. build_object_set_and_select_lists walks it, find_eligible_entry and the choice callbacks receive a
 * row, and save_context_and_dispatch_entry_type indexes it by the root's current entry. */
typedef struct SceneObjectSet {
    /* +0x00 is one word: the builder rewrites its low byte, shifts and masks it, and passes it whole to
     * populate_and_dispatch_entry_records. enum SceneObjectSetBits; bits 8-13 hold a 6-bit id copied into the spawn entries. */
    s32 flags;
    /* +0x04 the first spawn entry this row produced; the builder stores it and copies it into the select lists. */
    TownSpawnEntry *object_record;
    /* +0x08 the CD header of the row's data; non-zero means +0x10 is a choice table. */
    struct CdReadDescriptor *cd_header;
    /* +0x0C the row's data inside the scene image; the bytes up to it are written into the CD header at +0x08. */
    s8 *data;
    /* UNION: a row with a CD header has a table of choices, and a row without one has its spawn entries here. */
    union {
        SceneChoice *rows;
        TownSpawnEntry *spawn_entries;
    } choices;
    TownFlagDependency *flag_dependencies;
    s16 entry_flag;
    s16 flag_dependency_count;
} SceneObjectSet;


extern PackedResourceEntry scene_object_image_data[];

struct TextGlyphBody;

/* old_snowball_update_round_text.c */
void old_snowball_update_round_text(struct TextGlyphBody *text);

void init_cherrl_everyday_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void init_kay_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void init_mia_on_floor_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void init_lit_mesh_sprite(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh);

/* Callback entry points. */
void old_snowball_update_total_text(struct TextGlyphBody *text);

/* Functions and data declared for other files. */
void unlink_scene_list_node(void *node_record);

void old_tako_create_timed_sound(s16 object_value);

void build_object_set_and_select_lists(struct SceneObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w);
void build_object_set_and_select_lists_rev_b(struct SceneObjectSet *entries, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w);
PackedResourceEntry *find_entry_by_paired_key(PackedResourceEntry *entries, s32 key);
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, SceneObjectSet *set);
PackedResourceEntry *get_or_init_masked_entry(PackedResourceEntry *entries, SceneObjectSet *descriptor);

void init_runtime_pointers_from_shared_buffer(void);

s32 check_object_callback_returns_two(void);

struct SceneCollider;
s32 append_scene_list_node(struct SceneCollider *node);

extern u8 collection_actor_collision_bounds[];
extern char *collection_header_label_ptrs[9];
extern u8 collection_center_collision_bounds[];
extern u8 town_hud_gauge_collision_bounds[];
extern s32 falling_object_settled_sprite_sources[4];

extern s16 old_snowball_best_score; /* save data +0x33A0; the released game keeps the display style of the tower screen there and its
                                       * own snowball record at +0x35C0 */
extern u8 colored_object_sprite_frames[];
extern void *colored_object_sprite_frames_source_alias[];
extern u8 kind_table_target_initial_frames[];
extern u8 collection_actor_walk_frames[12];
extern u8 collection_actor_turn_frames[12];
extern u8 collection_actor_stop_frames[12];
extern u8 collection_actor_advance_frames[12];
extern u8 collection_actor_fadeout_frames[12];
extern u8 collection_actor_round_end_frames[12];
extern u8 collection_actor_launch_frames[12];
extern u8 collection_follower_sprite_frames[12];
extern u8 rising_score_sprite_source[];
extern s32 collection_actor_target_z_offset[3];
extern s16 collection_round_item_counts_tail[];
extern u8 collection_center_image_data[];
extern s16 collection_round_score_texts_tail[];
extern u8 cdhd_count_label[];
extern u8 object_count_trace_format[];
extern u8 object_select_count_expression_label[];
extern u8 object_set_count_expression_label[];
extern s16 repeat_entry_source_flag_id;
extern PackedResourceEntry rev_b_keyed_entry_table[];
extern TownSpawnEntry *scene_object_select_list[];
extern TownSpawnEntry rev_b_object_set_records[];

/* The second builder gets a contiguous selection buffer followed by
 * the CD header directory, beginning at 0x80016FC8. */
typedef struct TownSelectionBuffer {
    TownSpawnEntry *entries[16];
    PackedResourceEntry headers[8];
} TownSelectionBuffer;

extern u8 town_map_cache_buffer;
struct TownCollectionActor;
struct ObjectPosition;
struct SpriteFrameState;
void old_snowball_update_actor(struct TownCollectionActor *in0, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
struct BettingGame;
void old_wheel_update_controller(struct BettingGame *game);
struct BettingPanel;
struct LitMeshSprite;
void old_wheel_update_choice_panel(struct BettingPanel *control_data, struct ObjectPosition *position, struct LitMeshSprite *output_data);
struct FallingSceneController;
struct MenuLineBody;
struct SlotReelBody;
void old_slots_update_reel_scroll(struct SlotReelBody *reel);
struct SlotGaugeBody;
void old_slots_update_start_lever(struct SlotGaugeBody *, ObjectPosition *, LitMeshSprite *);
struct PairedIndicators;
void old_slots_update_pay_line(struct PairedIndicators *hud, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

extern TownSpawnEntry scene_object_set_work_buffer[];
extern u8 cdhd_count_second_label[0x10];
extern u8 object_count_trace_second_format[0x10];
extern u8 object_select_count_expression_second_label[0x10];
extern u8 object_set_count_expression_second_label[0x10];

void old_tako_create_tinted_particle(s32 color, s32 x, s32 y, s32 z);

#endif
