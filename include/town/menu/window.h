#ifndef MODULES_TOWN_TOWN_WINDOWS_H
#define MODULES_TOWN_TOWN_WINDOWS_H
#include "sdk/libc.h"
#include "slus/town_map_selection_data.h"
#include "sdk/libgte.h"
#include "town/shop/item_lookup.h"
#include "town/person/position.h"
#include "town/map/building_grid_g00638.h"


struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082D58.h"
#include "records/Rec_D_80082E80.h"
#include "shared/town_object.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "town/map/variant_data.h"
#include "town/menu.h"
#include "shared/vector.h"

typedef struct func_8009F880_S_8009CFE0_0 {
    u8 pad_00[0x84];
    u16 start_x;
    u16 start_y;
    u8 pad_88[0x10];
    TownSpawnEntry *spawn_entry;
} func_8009F880_S_8009CFE0_0;

#include "town/scene/resource.h"
#include "shared/town_pointees.h"
#include "shared/town_services.h"

typedef struct TownScriptBuffer {
    func_8009FE60_TownState *state;
    u8 payload[1];
} TownScriptBuffer;

typedef void (*func_8009FE60_InitCallback)(void *, s32, s32);

typedef struct func_800A0284_S_8009D9E4_0 {
    u16 unk_00;
    u16 unk_02;
    u16 unk_04;
    u16 unk_06;
    u16 unk_08;
    u16 unk_0A;
} func_800A0284_S_8009D9E4_0;

typedef struct func_800A0284_S_8009D9E4_1 {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    s16 unk_0A;
    s16 unk_0C;
    s16 unk_0E;
} func_800A0284_S_8009D9E4_1;

typedef struct func_800A02F0_S_8009DA50_1 {
    u16 unk_00;
    u16 unk_02;
    u8 pad_04[0x4];
    u16 unk_08;
    u16 unk_0A;
    u8 pad_0C[0x4];
    u16 unk_10;
    u16 unk_12;
    u8 pad_14[0x4];
    u16 unk_18;
    u16 unk_1A;
} func_800A02F0_S_8009DA50_1;

typedef struct func_800A0C10_TownRecord {
    u8 bytes[0x54];
} func_800A0C10_TownRecord;

typedef struct func_800A0C10_TownIndexEntry {
    u8 value;
    u8 pad[3];
} func_800A0C10_TownIndexEntry;

typedef struct func_800A0C10_TownPage {
    u8 pad[0x980];
    func_800A0C10_TownIndexEntry entries[0x40];
} func_800A0C10_TownPage;

typedef struct func_800A0C74_S_8009E3D4_0 {
    u8 pad_00[0x1E];
    u16 unk_1E;
} func_800A0C74_S_8009E3D4_0;

typedef struct func_800A0D8C_S_8009E4EC_0 {
    u8 pad_00[0x1E];
    u16 unk_1E;
} func_800A0D8C_S_8009E4EC_0;


typedef struct func_800A10FC_S_8009E85C_6 {
    u8 pad_00[0xA94];
    s32 unk_A94;
} func_800A10FC_S_8009E85C_6;

typedef struct TownWindowItemRecord { u8 pad_00[0x14]; u8 unk_14; u8 pad_15[0x37]; u8 kind; u8 type; s8 value; u8 monster_index; } TownWindowItemRecord;

#define NULL 0
#define TOWN_SYSTEM_SCRATCH ((TownScriptBuffer *)0x80016000U)
#define TB(idx, off) (D_80010000[(idx) * 4 + (off)])

void update_entry_builder(void);
void update_script_entry_lists(void);
void build_entry_list_and_process_items(void);
s32 spawn_town_entry_object(s32 callback_id, s32 angle_index, s32 state_94, u8 state_95, u8 state_96, u8 height_mode, s32 state_48, s16 coord_x, s16 coord_z, u8 *active_flag);
void initialize_town_resource_context(TownRectangle **entries);
void clear_script_entry_statuses(TownRectangle **entries);
void clear_record_status_bytes(TownSpawnEntry *records);
void compute_four_point_coordinate_bounds(u16 *points, SignedPair16 *max_point, SignedPair16 *min_point);
void collect_overlapping_rectangles(SignedPair16 *query_max, SignedPair16 *query_min, TownRectangle **entries, TownRectangle **matches);
void rectangle_to_four_corners(func_800A0284_S_8009D9E4_0 *rectangle, func_800A0284_S_8009D9E4_1 *vertices);
void process_eligible_entries(TownSpawnEntry *entries, void *bounds, s32 origin_x, s32 origin_y);
void retire_or_run_record_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void invoke_entity_callback_and_follow_up(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *callback_data);
void dispatch_object_or_switch_alternate_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void install_state_dispatch_callback(TownObjectRecord *object, ObjectPosition *position);
s32 store_target_record_script_state(void);
s32 open_monster_status_window(void);
s32 close_monster_status_window(void);
s32 create_selected_record_view(void);
s32 get_current_high_bit_flag(void);
s32 kewn_namewin_open(void);
s32 kewn_namewin_close_check(void);
s32 t_soukowin_open(void);
s32 t_soukowin_close_check(void);
void initialize_town_object_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *output);
void update_object_pulse_brightness(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *primitive);
void init_pulsing_item_entity(TownObjectRecord *entity, ObjectPosition *placement, struct SpriteFrameState *state);

#include "engine/node/registration.h"
void *initialize_scene_object_in_buffer(s32 flags_or_addr, void *buffer, s16 word_count);
#include "town/map.h"
#include "engine/object.h"
s32 check_four_vector_half_turn_gaps();
extern ObjectNodeHeader *allocate_list_node(s32 size, ObjectNodeHeader **list_head);

void unlink_node_if_registered(void *block_data);
#include "town/player/state.h"
void register_node_if_unregistered(void *block_data, void *registration_id);
struct MovingCollider;
#include "town/event/object.h"
extern void del_t_item_w_ptr(DungeonItemEntry *entry);
void restore_actor_stats_from_snapshot();
struct ActorRecord;
void *load_and_open_monster_status_display(struct ActorRecord *actor, s32 second_arg, s32 third_arg, s32 fourth_arg, s32 fifth_arg);
struct ObjectNodeHeader;
#include "engine/item.h"
#include "town/shop/resource_entry_initialization_g01156.h"

extern u8 lit_mesh_renderer_address[];
extern TownRectangle **town_script_slot_cursor;
extern s32 entry_builder_controller_buffer;
extern TownRectangle *town_overlap_slots[];
typedef void (*TownObjectCallback)(TownObjectRecord *state, ObjectPosition *position, SpriteFrameState *sprite);
extern TownObjectCallback town_object_callbacks[172];
extern u16 town_facing_angles[];
extern u8 window_node_list_storage[];
extern TownSceneBanks town_scene_bucket_banks;
extern TownServiceTable town_scene_service_callbacks;
extern TownResourceLinks town_resource_links;
extern void *window_sprites[];
extern s16 shared_animation_sprite_table_index;
extern s32 item_effect_descriptor;
struct CollisionBounds;
extern struct CollisionBounds item_object_bounds;
extern struct CollisionBounds tall_item_object_bounds;
extern u8 item_object_state_handlers[];
extern u8 alternate_item_object_state_handlers[];
extern void *D_80100B0C;
extern TownWindowItemRecord *town_target_record;
extern s32 item_kind_script_words[];
#include "town/data.h"
extern void *monster_status_window;
extern func_800A0C74_S_8009E3D4_0 *active_item_view;
extern s32 storage_window_handle;
extern u8 D_80010000[];
extern u8 T_80010000[];

void func_800C65C8(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_12_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void select_object_state_by_mode_2(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

void func_800C60DC(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_cherrl_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void init_selfi_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_1(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_11(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_11_context_variant(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_18_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
void initialize_scene_slot_6_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

#endif
