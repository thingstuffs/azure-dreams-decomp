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
    s16 descent_step;
    u8 pad_28[0x34];
    u16 center_x;
    u16 center_y;
    s16 center_z;
    u8 pad_62[0x2];
    s16 max_radius;
    s16 radius;
} EffectObjectGroupsBody;

enum SegmentFlashPhase {
    SEGMENT_FLASH_ATTACH = 0,
    SEGMENT_FLASH_BRIGHTEN = 1,
    SEGMENT_FLASH_DIM = 2
};

typedef struct ScreenTransitionEffectBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x23, 0x30-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    struct ObjectNodeHeader *owner; /* SEGMENT_FLASH_ATTACH uses the caster's sprite and position to place the flash */
    u8 pad_0C[0x18];
    SVECTOR attachment_offset;
    s16 phase;
    s16 offset_ready;
    u8 pad_30[0x98];
} ScreenTransitionEffectBody;

void pass_quarter_damage_to_target(ActorRecord *shield_bearer, ActorRecord *target);
void create_wrapped_texture_scroll(s16 scroll_step);
struct FivePointEffectBody;
void draw_sprite_or_fill_rect(s32 *line_start, s32 *line_end, GpuRectBuffer *rect, s16 fill,
                              struct FivePointEffectBody *effect);
s32 get_actor_and_equipment_elements(ActorRecord *actor, s32 mask, s32 use_weapon);
void pack_and_submit_cell_height_levels(void);
void update_packed_map_levels(void);
s32 try_reflect_spell_with_mirror(ActorRecord *target, u16 element_hit_flags, ActorRecord *attacker);

struct RectangleCopy;

/* Callback entry points. */
s32 queue_linked_visible_rectangle_copies(struct RectangleCopy *first_copy, ObjectPosition *first_position,
                                          struct SpriteFrameState *sprite);

void apply_attack_power_and_element_effects(ActorRecord *target, s16 base_power, s16 bonus_or_level_marker,
                                            s16 element_hit_flags, s16 hit_angle, ActorRecord *tagged_attacker,
                                            u16 hit_kind);
/* An attacker's address in the uncached mirror of RAM: the hit sounds as one without an attacker (AUDIO_IMPACT_1). */
#define ATTACKER_WITH_IMPACT_1(attacker) ((ActorRecord *)((u32)(attacker) | 0xA0000000))
#define ATTACKER_HAS_IMPACT_1(attacker) (((u32)(attacker) & 0x20000000) != 0)

void spawn_blinking_sprite_flash(s32 x, s32 y, s32 z);

struct SpriteQuadScratch;
void create_fullscreen_fade(s32 grayscale, s8 frames);
void queue_visible_rectangle_copy(struct RectangleCopy *copy_rect, struct SpriteQuadScratch *scratch);

struct DungeonItemEntry;
struct ObjectNodeHeader *create_item_target_selector(struct DungeonItemEntry *selection_data);

struct ActorRecord *prepare_directional_attack(struct ActorRecord *actor, struct SpriteFrameState *sprite, u32 facing,
                                               s32 distance, struct ActorRecord *target);
ActorRecord *resolve_attack_damage_and_effects(struct ActorRecord *attacker, struct SpriteFrameState *sprite,
                                               s16 attack_facing, s16 distance);

/* Rectangle buffers contain packed x/y and width/height words. */
struct DungeonParameters;
void draw_textured_ellipse(struct DungeonParameters *parameters, GpuRectBuffer *rect, u16 fill_rect,
                           u16 draw_mode);
void draw_transformed_sprite_with_clip_rect(void *body, void *clip_rect, void *screen_pos, s32 clear_bg,
                                            s16 priority_mode);

struct ObjectNodeHeader *create_five_point_effect(s16 tile_x, s16 tile_y, s16 pos_z,
                                                  struct SpriteSourceEntry *sprite_sources, s16 scale,
                                                  s32 particle_color, s32 (*completion_routine)(void));
struct ObjectNodeHeader *create_orbiting_color_particle(s16 x, s16 y, s16 z, s16 angle, s16 vertical_extent,
                                                        s16 angle_step, s32 target_color, s16 shift);

#include "shared/object_node.h"
struct TrailPoint;
struct SpritePartCommand;
void create_shrinking_trail_segment(ObjectNodeHeader **list_head, s32 start_x, s32 start_y, s32 start_z,
                                    struct TrailPoint *end_point, struct SpritePartCommand *trail_source,
                                    s16 blend_mode, s32 scale, s16 decay_rate);

void refresh_packed_grid_nibbles(void);

void create_actor_linked_effect(ActorRecord *actor);

#include "dungeon/effect/tracked_sprite.h"
#include "shared/sprite_part_command.h"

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
    u8 length;
    u32 command;
    u16 x;
    s16 y;
    u32 size;
} EllipseFillPacket;

struct ObjectNodeHeader *create_pulsing_tile_sprite(u16 tile_x, u16 tile_y, s16 coord_z, s32 channel_mask);
struct CentralChildEffectState;
void update_pulsing_color_fade(struct CentralChildEffectState *effect, ObjectPosition *unused_position,
                               struct SpriteFrameState *sprite);
void draw_transformed_sprite_parts(struct StripScreenPoint *position, void *body, u32 *ordering_table,
                                   s16 set_priority_pair);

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

struct ObjectNodeHeader *create_familiar_selection_marker(ActorRecord **entity_ref);

void update_selection_tile_markers(ActorRecord *entity, s32 selection);

/* Callbacks that the creators of the effect nodes install, and rebuild_packed_tile_heights, which is called
 * directly. */
struct ScreenTransitionSpellBody;
struct ObjectPosition;
struct SpriteFrameState;
void update_fire_shoot_spell(struct ScreenTransitionSpellBody *body, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);

void rebuild_packed_tile_heights(void);

/* The fourth argument of draw_transformed_sprite_with_clip_rect controls the background. */
enum ClipBackgroundMode {
    CLIP_KEEP_BACKGROUND = 0, /* Draw over the existing pixels in the rectangle */
    CLIP_CLEAR_BACKGROUND = 1, /* Fill the rectangle with black before the sprite is drawn */
};

/* The fifth clip argument passes through to draw_transformed_sprite_parts as draw_mode. */
enum ClipPriorityMode {
    CLIP_KEEP_PRIORITY = 0, /* Leave priority alone while drawing the clipped sprite */
    CLIP_SET_PRIORITY = 1, /* Queue priority commands on both sides of the sprite parts */
    CLIP_PAIRED_PRIORITY = 2, /* The same commands as CLIP_SET_PRIORITY; the draws in pairs pass this */
};

/* The draw_mode argument of draw_textured_ellipse controls blending of the segments. */
enum EllipseDrawMode {
    ELLIPSE_OPAQUE = 0, /* Draw the segments without enabling semi-transparency */
    ELLIPSE_ADDITIVE = 2, /* Add the ellipse color to the destination using BLEND_RATE_ADD */
};

/* The fill_rect argument of draw_textured_ellipse controls clearing the destination. */
enum EllipseFillMode {
    ELLIPSE_KEEP_RECT = 0, /* Leave existing pixels behind the ellipse */
    ELLIPSE_CLEAR_RECT = 1, /* Clear the destination rectangle to black before drawing the ellipse */
};

/* The mode of get_actor_and_equipment_elements chooses the equipment added to the actor mask. */
enum EquipmentElementMode {
    ELEMENTS_WITH_SHIELD = 0, /* Combine the target's own elements with those of its shield */
    ELEMENTS_WITH_WEAPON = 1, /* Combine the attacker's own elements with those of its sword or wand */
};

/* The seventh argument of each trail creator selects opacity or a one-based blend rate. */
enum TrailBlend {
    TRAIL_BLEND_OPAQUE = 0, /* Leave the semitransparency flags unset */
    TRAIL_BLEND_HALF = 1, /* Average the background and sprite */
    TRAIL_BLEND_ADD = 2, /* Add the sprite at full strength */
    TRAIL_BLEND_SUBTRACT = 3, /* Subtract the sprite from the background */
    TRAIL_BLEND_ADD_QUARTER = 4, /* Add a quarter of the sprite to the background */
};

/* The flag argument of create_fullscreen_fade selects the additive flash color. */
enum FullscreenFadeColor {
    FULLSCREEN_FADE_RED = 0, /* Fade only the red channel when the flag is clear */
    FULLSCREEN_FADE_WHITE = 1, /* Fade a white flash with equal red, green and blue levels */
};

/* Particle color passed to create_five_point_effect for return magic. */
#define RETURN_EFFECT_COLOR 0x208020 /* Tint the five-point return effect green */

/* The fourth argument to attack preparation and damage resolution measures tiles along the facing. */
enum AttackDistance {
    ATTACK_OWN_TILE = 0, /* Look for the target or place the impact on the attacker's tile */
    ATTACK_ADJACENT_TILE = 1, /* Look for the target on the next tile only */
};

#endif
