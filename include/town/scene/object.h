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
typedef struct TownObjectSet SquareSceneEntry;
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
} TownSceneChoice;

/* One flag-dependency row of an object set (8 bytes): each row names a source flag, a flag to clear and a flag to set
 * when the source is on. process_town_records walks the rows; resolve_entry_flag and apply_entry_position read them
 * by the selector of a position entry. */
typedef struct TownFlagDependency {
    s16 source_flag;
    s16 clear_flag;
    s16 target_flag;
    u8 pad_06[2];
} TownFlagDependency;

struct CdReadDescriptor;
/* One 0x1C-byte row of the scene's object-set table. The table is retail data in each scene image; a zero first
 * word ends it. build_object_set_and_select_lists walks it, find_eligible_entry and the choice callbacks receive a
 * row, and save_context_and_dispatch_entry_type indexes it by the root's current entry. */
typedef struct TownObjectSet {
    /* +0x00 is one word: the builder rewrites its low byte, shifts and masks it, and passes it whole to
     * populate_and_dispatch_entry_records. Low byte: the selected choice. Bit 15: hidden from the select lists.
     * Bits 8-13: a 6-bit id copied into the spawn entries. Bits 16-29: the 14-bit key that
     * find_masked_record_and_initialize matches (bit 23 also picks the group bank, bits 24-29 the group). */
    s32 flags;
    /* +0x04 the first spawn entry this row produced; the builder stores it and copies it into the select lists. */
    TownSpawnEntry *object_record;
    /* +0x08 the CD header of the row's data; non-zero means +0x10 is a choice table. */
    struct CdReadDescriptor *cd_header;
    /* +0x0C the row's data inside the scene image; the bytes up to it are written into the CD header at +0x08. */
    s8 *data;
    TownSceneChoice *choices;
    TownFlagDependency *flag_dependencies;
    s16 entry_flag;
    s16 flag_dependency_count;
} TownObjectSet;


extern PackedResourceEntry scene_object_image_data[];

struct TextGlyphBody;

/* tick_timed_object_and_mark_complete.c */
void old_snowball_update_round_text(struct TextGlyphBody *text);

void initialize_scene_slot_thirteen(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void initialize_scene_slot_forty_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void initialize_scene_slot_ten(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void init_lit_mesh_sprite(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh);

/* Callback entry points. */
void old_snowball_update_total_text(struct TextGlyphBody *text);

/* Functions and data declared for other files. */
void unlink_scene_list_node(void *node_record);

void old_tako_create_timed_sound(s16 object_value);

void build_object_set_and_select_lists(struct TownObjectSet *records, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w);
void build_object_set_and_select_lists_rev_b(struct TownObjectSet *entries, TownSpawnEntry *ost_w, TownSpawnEntry **osel_w);
PackedResourceEntry *find_entry_by_paired_key(PackedResourceEntry *entries, s32 key);
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, TownObjectSet *set);
PackedResourceEntry *get_or_init_masked_entry(PackedResourceEntry *entries, TownObjectSet *descriptor);

void init_runtime_pointers_from_shared_buffer(void);

s32 check_object_callback_returns_two(void);

struct SceneCollider;
s32 append_scene_list_node(struct SceneCollider *node);

extern u8 collection_actor_collision_bounds[];
extern char *collection_header_label_ptrs_tail[];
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
extern char collection_total_score_text[4];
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
