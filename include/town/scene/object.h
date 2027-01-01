#ifndef TOWN_SCENE_OBJECT_H
#define TOWN_SCENE_OBJECT_H

#include "common.h"
#include "shared/town_object.h"
#include "shared/resident_resources.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "town/map/variant_data.h"

/* Square-scene choice records. Consumers index 16-byte entries, call the
 * predicate at +0, call the text selector at +4, and read the flag at +12. */
typedef struct SceneObjectSet SquareSceneEntry;
typedef s32 (*TownChoicePredicate)(SquareSceneEntry *, s32);
/* A choice returns the script cursor for the message VM, or null. */
typedef u8 *(*TownChoiceText)(SquareSceneEntry *, s32, s32);
typedef struct {
    TownChoicePredicate predicate;
    TownChoiceText select_response;
    TownSpawnEntry *spawn_entries; /* what the choice puts into the scene; some predicates set it */
    s16 script_flag;
    s16 reserved;
} SceneChoice;

/* One flag-dependency row of an object set (8 bytes). update_flag_dependencies_and_clear_sources goes through the rows: it clears
 * repeat_flag, sets target_flag if source_flag is on (but clears it while the flag scene_dependency_ids[1] is off),
 * and then clears source_flag. resolve_entry_flag and update_entry_flags_and_get_response read a row using
 * ScenePositionEntry.flag_row_index. An earlier version of these routines works on pairs (FlagPairObjectSet). */
typedef struct TownFlagDependency {
    s16 source_flag;
    s16 repeat_flag;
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
 * row, and save_context_and_dispatch_entry_type takes the row that the scene root's object_set_index names. */
typedef struct SceneObjectSet {
    /* +0x00 is one word: the builder rewrites its low byte, shifts and masks it, and passes it whole to
     * populate_and_dispatch_entry_records. enum SceneObjectSetBits; bits 8-13 hold a 6-bit id copied into the spawn entries. */
    s32 flags;
    /* +0x04 the first spawn entry this row produced; the builder stores it and copies it into the select lists. */
    TownSpawnEntry *object_record;
    /* +0x08 the CD header of the row's data; non-zero means +0x10 is a choice table. */
    struct CdReadDescriptor *cd_header;
    /* On first use of a key, the CD byte count is the distance from the scene's CD header offset base to this
     * pointer plus four. */
    s8 *cd_load_end;
    /* UNION: a row with a CD header has a table of choices, and a row without one has its spawn entries here. */
    union {
        SceneChoice *rows;
        TownSpawnEntry *spawn_entries;
    } choices;
    TownFlagDependency *flag_dependencies;
    s16 entry_flag;
    s16 flag_dependency_count;
} SceneObjectSet;

/* The object set in the images that hold the earlier version of the set routines
 * (build_flag_pair_object_set_and_select_lists, copy_flag_pair_and_get_record_result, and run_callbacks_until_zero or,
 * in one image, find_first_zero_choice_predicate): the layout of SceneObjectSet, but its flag rows are pairs of a
 * source and a target, with no third flag. */
struct FlagPairObjectSet;
typedef struct FlagPairChoice {
    s32 (*predicate)(struct FlagPairObjectSet *set, s32 choice_index);
    u8 *(*text)(struct FlagPairObjectSet *set, s32 choice_index, s32 slot);
    TownSpawnEntry *spawn_entries; /* what the choice puts into the scene */
    s16 script_flag;
    s16 reserved;
} FlagPairChoice;

typedef struct FlagPairObjectSet {
    s32 flags; /* enum SceneObjectSetBits */
    TownSpawnEntry *object_record;
    struct CdReadDescriptor *cd_header;
    s8 *data;
    /* UNION: a row with a CD header has a table of choices, and a row without one has its spawn entries here. */
    union {
        FlagPairChoice *rows;
        TownSpawnEntry *spawn_entries;
    } choices;
    struct FlagTestTargetPair16 *flag_pairs;
    s16 entry_flag;
    s16 flag_pair_count;
} FlagPairObjectSet;

extern PackedResourceEntry scene_object_image_data[];

struct TextGlyphBody;

void init_lit_mesh_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Collider list operations, object-set builders and resource lookups. */

void build_object_set_and_select_lists(struct SceneObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w);
void build_flag_pair_object_set_and_select_lists(FlagPairObjectSet *entries, TownSpawnEntry *ost_w,
                                                 TownSpawnEntry **osel_w);
PackedResourceEntry *find_resource_by_packed_key(PackedResourceEntry *entries, s32 key);
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, SceneObjectSet *set);
PackedResourceEntry *get_or_init_masked_entry(PackedResourceEntry *entries, FlagPairObjectSet *set);

void init_scene_object_lists_and_resources(void);

s32 check_two_or_more_home_records_and_rank_two(void);

struct SceneCollider;
s32 append_scene_list_node(struct SceneCollider *node);

extern u8 collection_actor_collision_bounds[];
extern char *collection_header_label_ptrs[9];
extern u8 old_wheel_center_bounds[];
extern u8 town_hud_gauge_collision_bounds[];
extern struct SpritePartCommand *falling_object_settled_sprite_sources[3];

extern s16 old_snowball_best_score; /* save data +0x33A0; the released game keeps the display style of the tower screen there and its
                                       * own snowball record at +0x35C0 */
extern u8 colored_object_sprite_frames[];
extern void *colored_object_sprite_frames_source_alias[];
extern u8 old_snowball_target_frames[];
extern u8 collection_actor_walk_frames[12];
extern u8 collection_actor_turn_frames[12];
extern u8 collection_actor_stop_frames[12];
extern u8 collection_actor_advance_frames[12];
extern u8 collection_actor_fadeout_frames[12];
extern u8 collection_actor_round_end_frames[12];
extern u8 collection_actor_launch_frames[12];
extern u8 collection_follower_sprite_frames[12];
extern struct SpritePartCommand old_tako_projectile_sprite_source[1];
extern s16 collection_round_item_counts_tail[];
extern u8 old_wheel_palette_row_backup[];
extern s16 collection_round_score_texts_tail[];
extern char cdhd_count_label[];
extern char object_count_trace_format[];
extern char object_select_count_expression_label[];
extern char spawn_entry_count_expression_label[];
extern s16 repeat_entry_source_flag_id;
extern PackedResourceEntry rev_b_keyed_entry_table[];
extern TownSpawnEntry *scene_object_select_list[];
extern TownSpawnEntry rev_b_spawn_entries[];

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
struct BettingGame;
void old_wheel_update_controller(struct BettingGame *game);
struct BettingPanel;
struct LitMeshSprite;
struct MenuLineBody;
struct SlotReelBody;
struct SlotGaugeBody;
struct PairedIndicators;

extern TownSpawnEntry scene_object_set_work_buffer[];
extern char cdhd_count_second_label[0x10];
extern char object_count_trace_second_format[0x10];
extern char object_select_count_expression_second_label[0x10];
extern char spawn_entry_count_expression_second_label[0x10];

#endif
