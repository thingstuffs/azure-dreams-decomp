#ifndef DUNGEON_EFFECT_SCREEN_H
#define DUNGEON_EFFECT_SCREEN_H
struct SpriteFrameState;
struct StripScreenPoint;
struct SpriteSourceEntry;

/* Prototypes of the functions defined in src/dungeon/effect/screen/. */
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "shared/entity.h"

/* State shared by the staged effect creator and fade callback. */
typedef struct EffectObjectGroupsBody {
    /* PAD: The 80 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0xA];
    s16 stage;
    u8 pad_0C[0xC];
    s16 spin_angle;
    s16 stage_ticks;
    u16 spin_speed;
    u8 pad_1E[0x4];
    s16 object_index;
    s16 group_index;
    s16 rise_step;
    u8 pad_28[0x34];
    u16 center_x;
    u16 center_y;
    s16 center_z;
    u8 pad_62[0x2];
    s16 max_radius;
    s16 radius;
} EffectObjectGroupsBody;

typedef struct ScreenTransitionEffectBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x23, 0x30-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    struct ObjectNodeHeader *owner; /* the caster's node; the flash follows its sprite and position */
    u8 pad_0C[0x18];
    SVECTOR attachment_offset;
    s16 phase;
    s16 offset_ready;
    u8 pad_30[0x98];
} ScreenTransitionEffectBody;

void pass_quarter_damage_to_target(ActorRecord *body, ActorRecord *target);
void create_wrapped_texture_scroll(s16 scroll_step);
struct FivePointEffectBody;
void draw_sprite_or_fill_rect(s32 *line_start, s32 *line_end, GpuRectBuffer *rect, s16 fill, struct FivePointEffectBody *effect);
s32 get_masked_record_flags(ActorRecord *actor, s32 mask, s32 mode);
void pack_and_submit_cell_height_levels(void);
void update_packed_map_levels(void);
s32 try_trigger_target_record_effect(ActorRecord *actor, u16 flags, ActorRecord *record_in);

struct RectangleCopy;

/* Callback entry points. */
s32 queue_linked_visible_rectangle_copies(struct RectangleCopy *initial_state, ObjectPosition *input_values, struct SpriteFrameState *sprite);

void apply_attack_power_and_element_effects(ActorRecord *target, s16 base_power, s16 power_bonus, s16 elements, s16 hit_angle, ActorRecord *attacker, u16 hit_kind);

/* Functions and data declared for other files. */
void spawn_blinking_sprite_flash(s32 x, s32 y, s32 z);

struct SpriteQuadScratch;
void create_fullscreen_fade(s32 flag, s8 frames);
void queue_visible_rectangle_copy(struct RectangleCopy *copy_rect, struct SpriteQuadScratch *scratch);

struct DungeonItemEntry;
void *create_item_target_selector(struct DungeonItemEntry *selection_data);

struct ActorRecord *prepare_directional_attack(struct ActorRecord *actor, struct SpriteFrameState *sprite, u32 facing, s32 distance, struct ActorRecord *target);
void *resolve_attack_damage_and_effects(struct ActorRecord *attacker, struct SpriteFrameState *sprite, s16 direction, s16 distance);

/* Rectangle buffers contain packed x/y and width/height words. */
void draw_textured_ellipse(void *parameters, GpuRectBuffer *rectangle, u16 fill_rect, u16 draw_mode);
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);

void *create_five_point_effect(s16 tile_x, s16 tile_y, s16 pos_z, struct SpriteSourceEntry *sprite_sources, s16 scale, s32 setup_word_5c, s32 (*completion_routine)(void));
void *create_orbiting_color_particle(s16 x, s16 y, s16 z, s16 angle, s16 value_50, s16 value_58, s32 state_word, s16 value_48);

#include "shared/object_node.h"
struct TrailPoint;
struct SpritePartCommand;
void create_attenuating_moving_effect(ObjectNodeHeader **alloc_arg, s32 child_x, s32 child_y, s32 child_z, struct TrailPoint *input, struct SpritePartCommand *trail_source, s16 step_count, s32 range_value, s16 object_tag);

void refresh_packed_grid_nibbles(void);

void create_actor_linked_effect(ActorRecord *actor);

#include "dungeon/effect/tracked_sprite.h"
#include "shared/sprite_part_command.h"

ScreenTransitionEffectBody *create_screen_ellipse_effect(ObjectPosition *origin, ActorRecord *caster);

extern u8 dungeon_battle_attack_possessive_tail_message[12];
extern u8 dungeon_battle_damage_tail_message[11];
extern u8 dungeon_battle_deflected_attack_tail_message[24];
extern u8 dungeon_battle_in_battle_tail_message[26];
extern u8 dungeon_battle_damage_infix_message[13];
extern u8 dungeon_battle_suffered_infix_message[13];
extern u8 dungeon_battle_trap_discovered_tail_message[23];
extern u8 dungeon_shield_damage_power_lead_message[];
extern u8 dungeon_shield_damage_to_infix_message[];
typedef struct TrailPoint {
    u16 x;
    u16 y;
    u16 z;
} TrailPoint;

typedef struct {
    u8 next_addr[3];
    u8 type;
    u32 command;
    u16 x;
    s16 y;
    u32 wordC;
} EllipseFillPacket;

void *create_linked_effect_segments(ObjectPosition *position);
void *create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 user_data);
struct CentralChildEffectState;
void update_pulsing_color_fade(struct CentralChildEffectState *effect, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void draw_transformed_sprite_parts(struct StripScreenPoint *position, void *context, u32 *ordering_table, s16 draw_mode);

extern u8 screen_ellipse_effect_sprite_commands[9];
extern u8 screen_transition_compressed_image[];

extern u8 dungeon_shield_damage_suffix_text[];
extern u8 item_target_selector_sprite_commands[];
extern u16 menu_effect_cached_selection;
extern u16 menu_effect_cached_facing;
extern u16 pulsing_tile_sprite_remove_flag;
extern u8 action_forward_tile_ranges[];
extern ActorRecord *menu_effect_cached_actor;

extern SpritePartCommand arcing_effect_default_commands[];

void *create_familiar_selection_marker(ActorRecord **entity_ref);

void update_selection_tile_markers(ActorRecord *entity, s32 selection);

/* Node callbacks with no C caller: the runtime shows each installed by its creator and called by the node
 * update or draw dispatcher. Declared here so the definitions are checked against one prototype. */
struct ScreenTransitionSpellBody;
struct ObjectPosition;
struct SpriteFrameState;
void update_fire_shoot_spell(struct ScreenTransitionSpellBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void advance_linked_segment_flash(ScreenTransitionEffectBody *effect, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void process_global_buffer_and_submit(void);
#endif
