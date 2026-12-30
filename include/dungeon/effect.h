#ifndef DUNGEON_EFFECT_H
#define DUNGEON_EFFECT_H
struct SpriteFrameState;
struct OrbitingTeleportEffectBody;
struct ViewSlotWork;

/* Prototypes of the functions defined in src/dungeon/effect/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/effect/object.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect/motion/variant_effect_with_random_motion.h"

/* Difference of two positions, one s32 per axis (the direction-angle helpers' stack delta). */
typedef struct PositionDelta {
    s32 x;
    s32 y;
    s32 z;
} PositionDelta;

/* What create_actor_value_popup shows: a kind, POPUP_FLASHING or not, and in the low four bits the palette of the text:
 * 0 HP by an item or a wand, 2 for actors with ACTOR_BASE_PLAYER_SIDE, 3 for the others, for damage and for failed effects,
 * 4 healing spells and the percentage of an egg, 7 gold. */
enum ActorValuePopupFormat {
    POPUP_NUMBER = 0,
    POPUP_HP_RESTORED = 0x10, /* by an item or a wand: an icon before the number */
    POPUP_ICON_AFTER_HP = 0x20, /* Prefix the number with the glyph following the HP icon */
    POPUP_PLUS_PREFIX = 0x30, /* Write a plus sign at the start. The digits overwrite it */
    POPUP_MINUS_PREFIX = 0x40, /* Place a minus sign before the number */
    POPUP_STAT_HALVED = 0x50, /* attack or defense taken away */
    POPUP_ICON_AFTER_STAT = 0x60, /* Prefix the number with the glyph following the stat icon */
    POPUP_EXPERIENCE = 0x80,  /* the number and EXP */
    POPUP_GOLD = 0x90,        /* the number and G */
    POPUP_PERCENT = 0xA0,     /* the number and a percent sign */
    POPUP_FLASHING = 0x8000
};

/* Values for create_actor_value_popup that show a word in place of a number. */
enum ActorValuePopupLabel {
    POPUP_LABEL_MISS = -1,
    POPUP_LABEL_LEVEL_UP = -2,
    POPUP_LABEL_LEVEL_DOWN = -3
};

/* Salaman's linked sprite effect follows its source or fades at a copied position. */
typedef struct SourceLinkedFadeEffectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA7, 0xAC-0xB3 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal with copy_position set; the object that
     * follows its source node was observed in part of its life. */
    u8 pad_00[0x96];
    s16 fade_steps_left;
    u8 pad_98[0x10];
    void *source_node;
    u8 pad_AC[0x8];
    s16 copy_position;
} SourceLinkedFadeEffectBody;
void apply_spell_element_bonus(s16 spell_id, ActorRecord *unused_target, ActorRecord *actor);
void *create_manoeva_actor_at_tile(s16 spawn_flags, s32 tile_x, s32 tile_y, s32 spawn_height,
                                   struct SpritePartCommand *sprite_source);
void create_record_with_effect_callback(void);
struct ActorRecord;
void *create_actor_value_popup(s32 flags_or_letter, struct ActorRecord *actor, s16 amount_or_label_code,
                               u16 callback_mode);
void update_manoeva_item_disguise_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor);
void update_manoeva_item_disguise_and_fade(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor);
void spawn_ground_burst_for_tile(ObjectPosition *origin);
void process_nearby_object_midpoint(SpriteFrameState *start_sprite, SpriteFrameState *end_sprite,
                                    s16 start_height, s16 end_height, s16 transition_frames, s32 view_offset_z);
void run_indexed_callback_list(s16 list_index);
void spawn_directed_and_scattered_particles(s32 x, s32 y, s32 z);
void *spawn_randomized_particle_burst(s16 x, s16 y, s16 z, s32 color, u16 blend_mode, s16 play_sound);

void advance_actor_attack_sequence(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void update_scattered_particle(VariantEffectWithRandomMotionBody *effect, ObjectPosition *position,
                               SpriteFrameState *sprite);

struct PointRecord;
struct ObjectPosition;

/* Callback entry points. */
s32 draw_linked_sprites_with_zero_depth_adjustment(ActorRecord *actor, ObjectPosition *position,
                                                   SpriteFrameState *sprite);
/* A jitter child shakes about its own spawn point; its other end follows the preceding child's position, when there is
 * one. The controller cycles its seven sprite commands and passes the child's index as the jitter phase. */
typedef struct JitterEffectBody {
    /* PAD: Bytes 0x00-0x13, 0x1E-0x2D, 0x30-0x31, 0x34-0x3B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x14];
    ObjectPosition *anchor;
    u16 base_position[3];
    u8 pad_1e[0x10];
    s16 fade_step; /* Set to 8 but unused. Each update subtracts 8 and adds half the phase to fade. */
    u8 pad_30[2];
    s16 phase;
    u8 pad_34[8];
    s16 fade;
} JitterEffectBody;
void jitter_effect_position_and_fade(JitterEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

#include "shared/dungeon_moving_views.h"
#include "shared/sprite_part_command.h"
void follow_sprite_point_and_emit_trail(PayloadObjectBody *body, ObjectPosition *position);

struct Other;
s32 prepare_quarter_damage_return(ActorRecord *target, ActorRecord *source);
s32 draw_linked_segment_aligned_quads(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite);
s16 start_camera_tracking_if_near(struct ObjectNodeHeader *tracked_object, ObjectPosition *target,
                                  s32 transition_frames, s32 view_offset_z);
void start_camera_tracking_of_point_if_near(struct ObjectNodeHeader *object, s32 x, s32 y, s32 height,
                                            s32 frames_or_distance, s32 view_offset_z);

struct ObjectNodeHeader;
struct DungeonItemEntry;
void *create_item_drop_effect(u32 x, u32 y, s32 z, struct DungeonItemEntry *item);
void *create_radial_shaded_line_segment(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset,
                                        struct ObjectNodeHeader **allocation_head);
void transform_mesh_and_append_draw_packets(struct OrbitingTeleportEffectBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite, s32 depth_offset);

s32 apply_camera_offset_and_select_target(ObjectNodeHeader *object, struct ObjectPosition *source_pos,
                                          s32 transition_frames, s32 view_offset_z);

void adjust_tile_item_and_object_heights(s16 x, s16 y, s16 height_delta);
void *create_uneven_ground_trap(s32 center_x, s32 center_y, s16 unused_value, ActorRecord *unused_actor,
                                s32 reverse_offset);
void create_bomb_trap_explosion(u16 x, u16 y, s16 z);
struct ObjectNodeHeader *create_go_up_trap_effect(s16 tile_x, u16 tile_y, s16 height, struct ActorRecord *owner);
void *create_bomb_trap_ray(s16 tile_x, s16 tile_y, s16 z, s16 angle, s16 render_mode, u16 paired_segment);
struct DampedParticleBurstBody;
void damp_effect_motion_and_fade(struct DampedParticleBurstBody *body, ObjectPosition *position,
                                 SpriteFrameState *sprite);
struct FloorCollapseWork;
void update_floor_collapse(struct FloorCollapseWork *collapse);
void draw_sprite_parts_as_quad_grid(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                    s16 depth_bias);
void *create_radial_shaded_line_segment(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset,
                                        ObjectNodeHeader **allocation_head);
void flag_all_actors_for_ground_refresh(void);
s32 apply_frog_status_if_eligible(ActorRecord *entity, s8 duration);
void set_tile_item_and_object_heights(s16 x, s16 y, s16 ground_height);
void spawn_vertical_particle_burst(s16 x, s16 y, s16 z, struct SpriteSourceEntry *sprite_source, s16 play_sound);
s32 spring_bomb_trap(ActorRecord *actor, s16 slot);
void update_target_tracking_and_transition(struct ViewSlotWork *tracker);

struct ActorValuePopupBody;
void update_value_popup_fading_out(struct ActorValuePopupBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);
void update_value_popup_shrinking_out(struct ActorValuePopupBody *effect, ObjectPosition *position,
                                      SpriteFrameState *sprite);

struct OrbitRingSpell;
struct ObjectPosition;
void update_deaheal_spell(struct OrbitRingSpell *spell, struct ObjectPosition *position, SpriteFrameState *sprite);
/* The callback at 0x80024714 reads only its first argument. */
struct GrowingTargetRipple;
s32 draw_rippled_screen_strips(struct GrowingTargetRipple *ripple, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);

extern u8 egg_bomb_no_room_message[];
extern u8 egg_bomb_spawn_prefix_text[20];
extern u8 egg_bomb_spawn_suffix_text[12];
extern u8 *value_popup_label_texts[];

extern SpritePartTexture pulsing_orb_sprite_part;

struct EggBombBody;
void update_egg_bomb_sequence(struct EggBombBody *egg_bomb, ObjectPosition *position, SpriteFrameState *sprite);

void update_manoeva_item_disguise_motion(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

s32 choose_random_sign(void);

struct TravelingSpellBody;
struct SpriteFrameState;
void update_lesleep_spell(struct TravelingSpellBody *spell, struct ObjectPosition *position,
                          struct SpriteFrameState *sprite);

/* The action table forwards the same actor as the first and last arguments. */
void update_monster_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_carried_manoeva_item_disguise(void *, struct ObjectPosition *, struct SpriteFrameState *,
                                          struct ActorRecord *);

/* Linked copy of draw_linked_sprites_with_zero_depth_adjustment. */
s32 draw_linked_ribbon_center_lines(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Dungeon setup installs this camera callback in view slot 0. run_view_slot_callback calls it indirectly with the
 * slot's tracking work. This prototype checks the definition and the assignment. */
void ease_camera_to_target_then_follow_player(struct ViewSlotWork *camera);

/* The play_sound argument of spawn_randomized_particle_burst controls the poison sound. */
enum BurstSoundMode {
    BURST_SOUND_OFF = 0, /* Spawn the particles without playing the poison sound */
    BURST_SOUND_ON = 1, /* Play the poison sound when starting the burst */
};

/* The low four bits of the create_actor_value_popup flags select the text palette. */
enum PopupPalette {
    POPUP_PALETTE_HP = 0, /* Use the default palette for HP restored by items or wands */
    POPUP_PALETTE_PLAYER_SIDE = 2, /* Show experience and level gains for actors on the player’s side */
    POPUP_PALETTE_DAMAGE = 3, /* Damage, misses and losses, and what the opposing side gains */
    POPUP_PALETTE_HEAL_OR_EGG = 4, /* Show HP gains from spells or progress toward hatching an egg */
    POPUP_PALETTE_GOLD = 7, /* Palette of an amount of gold */
};

/* VRAM coordinates of the mesh palette and the row it shares with fragment palettes. */
enum DungeonEffectPalette {
    DUNGEON_EFFECT_CLUT_X = 240, /* Use the palette shared by the shaded mesh faces and many dungeon sprites */
    DUNGEON_EFFECT_CLUT_Y = 503, /* Select the palette row used by the mesh faces and fragment emitters */
};

/* VRAM origin passed to GetTPage for the shared four-bit particle texture page. */
enum DungeonParticlePage {
    PARTICLE_PAGE_Y = 256, /* Use the vertical origin of the particle texture page */
    PARTICLE_PAGE_X = 704, /* Use the horizontal origin of the particle texture page */
};

/* Origin of the palette row used for cycling and fixed-color effect sprites. */
enum EffectPaletteRow {
    EFFECT_PALETTE_BASE_X = 0, /* Start at the first palette on the cycling sprite row */
    EFFECT_PALETTE_ROW_Y = 504, /* Use the row containing the cycling sprite palettes and the healing palette */
};

/* The callback_mode argument of create_actor_value_popup selects how the text leaves. */
enum ActorValuePopupExit {
    POPUP_FADE_OUT = 0, /* Fade the text away after the bounce */
    POPUP_SHRINK_OUT = 1, /* Shrink and lower the text after the bounce */
};

/* The particle color for poison identifies the status when it takes effect or is cured. */
#define POISON_PARTICLE_RGB 0x802080 /* Tint poison bursts and curing particles purple */

#endif
