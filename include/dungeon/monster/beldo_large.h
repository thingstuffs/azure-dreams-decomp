#ifndef DUNGEON_MONSTER_BELDO_LARGE_H
#define DUNGEON_MONSTER_BELDO_LARGE_H

/* Prototypes of the functions defined in src/dungeon/monster/beldo_large/. */
#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"
#include "engine/graphics/image_commands.h"

extern u8 encounter_cd_ready;
/* The CD read of the encounter goes here; the first command heads a list, linked by distances in bytes. */
extern CdImageStreamCommand encounter_image_load_commands[1];

#include "shared/sprite_part_command.h"

extern SpritePartTexture encounter_overlay_part_command;

/* State shared by encounter overlay construction and its slide callback. */
typedef struct EncounterOverlayBody {
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[0x4];
    s16 slide_timer;
    u8 pad_1A[0x2];
    s16 variant;
    u8 pad_1E[0xA];
    SpritePartTexture command;
} EncounterOverlayBody;

/* EncounterOverlayBody.variant selects the encounter object slot and its texture. */
enum BeldoOverlayVariant {
    BELDO_OVERLAY_PRIMARY = 0, /* Use the encounter part command and clear the first slot when the slide ends */
    BELDO_OVERLAY_SECONDARY = 1, /* Use Beldo's overlay texture and clear the second slot when the slide ends */
};

/* create_encounter_view_darkener attaches the copied command to its sprite. */
typedef struct EncounterDarkenerBody {
    /* PAD: Bytes 0x00-0x27 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x28];
    SpritePartTexture command;
} EncounterDarkenerBody;

/* Each of Beldo's 16 ring segments stores four corners and a base color. It uses them to draw two rows of ribbon
 * that fade together. */
typedef struct MultiFormSegmentRingBody {
    u8 base_r;
    u8 base_g;
    u8 base_b;
    u8 pad_03[0x0F];
    s16 phase;
    u8 pad_14[0x4];
    s16 phase_timer;
    u16 sound_timer;
    s16 texture_column;
    u16 frame_count;
    u8 pad_20[0x54];
    s16 vertices[4][3]; /* +0x74, two pairs of endpoints copied into each ribbon segment */
} MultiFormSegmentRingBody;

/* MultiFormSegmentRingBody.phase controls the color and lifetime of a ring segment. */
enum BeldoRingPhase {
    BELDO_RING_FADE_IN = 0, /* Raise the color channels from black toward their base levels */
    BELDO_RING_HOLD = 1, /* Keep drawing at the current brightness until the encounter advances the ring */
    BELDO_RING_WAIT_TO_FADE = 2, /* Count up for twenty ticks before setting up the fade */
    BELDO_RING_START_FADE = 3, /* Load the countdown for the fade to black */
    BELDO_RING_FADE_OUT = 4, /* Lower each channel in proportion to the remaining fade time */
    BELDO_RING_REMOVE = 5, /* Stop the repeating sound and mark the segment for removal */
};

/* Callback state initialized by create_scripted_sword_equip_sprite. */
typedef struct ActionOffsetObjectBody {
    /* PAD: Bytes 0x00-0x11, 0x14-0x23, 0x28-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x12];
    s16 phase; /* 0: follow the script node; 3: equip the scripted weapon and retire */
    u8 pad_14[0x10];
    ActorRecord *owner;
    u8 pad_28[0x30];
    s8 tile_x;
    s8 tile_y;
} ActionOffsetObjectBody;

#define SWORD_EQUIP_PLAYER 3 /* ActionOffsetObjectBody.phase: equip the player with the sword and retire */

/* Motion state, source link, tile coordinates, and height accumulator for the linked encounter object. */
typedef struct LinkedObjectPositionBody {
    /* PAD: The 82 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[0x4];
    u16 bob_counter;
    u8 pad_1A[0xA];
    ActorRecord *owner;
    u8 pad_28[0x30];
    s8 tile_x;
    s8 tile_y;
    u8 pad_5A[0x2];
    s32 height_offset;
} LinkedObjectPositionBody;

/* Phase and frame counter for the secondary encounter blink callback. */
typedef struct SecondaryEncounterObjectBody {
    /* PAD: Bytes 0x00-0x11, 0x14-0x17 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[0x4];
    s16 frame;
} SecondaryEncounterObjectBody;

/* Phase, frame count and launch velocity for the installed player-centered emitter. */
typedef struct PlayerCenteredSequenceEffectBody {
    /* PAD: The 84 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[4];
    s16 frame;
    u8 pad_1A[0xE];
    SpritePartTexture sprite_source;
    u8 pad_34[0x30];
    s32 launch_velocity;
} PlayerCenteredSequenceEffectBody;
/* Body of the burst effect that create_player_attack_burst_effect starts (alloc_flagged_object_node(0x112), the
 * update callback update_player_breath_burst_against_beldo, drawn through project_sprite_chain). */
typedef struct EncounterBurstBody {
    /* PAD: Bytes 0x00-0x11, 0x14-0x17 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x12];
    s16 phase; /* 0 waits for the player's attack (action 0x11), 1 brightens the reference tile and ramps the particle
                * emission, 2 emits the projectile bursts and fades the tile back, 3 removes the node; each of 0, 1 and
                * 2 ends by adding one */
    u8 pad_14[0x4];
    s16 ticks; /* ticks spent in the current phase: the creator and the ends of phases 0 and 1 clear it, phases 1 and
                * 2 count it up */
} EncounterBurstBody;
extern ObjectNodeHeader *beldo_camera_object;

extern ObjectNodeHeader *secondary_encounter_object;

/* The length of multi_form_ring_segments sets the size of both ring loops. */
#define BELDO_RING_SEGMENT_COUNT 16 /* Allocate and advance all the segments that make up a complete ring */

/* Both the constructor and phase loop visit sixteen node slots. */
extern ObjectNodeHeader *multi_form_ring_segments[BELDO_RING_SEGMENT_COUNT];

extern ObjectNodeHeader *encounter_offset_object;

void create_multi_form_segment_ring(ObjectPosition *origin);
void update_kewne_scene_and_town_return(ActorRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

void update_beldo_large_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_hikewne_egg_and_place_on_landing(LinkedObjectPositionBody *motion, ObjectPosition *position,
                                             SpriteFrameState *sprite);
struct CdReadCommand;
struct CdReadCommand *prepare_encounter_resource_descriptor(s32 image_set);
void start_encounter_cd_read(s32 resource_index);

/* Callback entry points. */
void update_timed_blink_effect(SecondaryEncounterObjectBody *blink_effect, ObjectPosition *unused_position,
                               SpriteFrameState *sprite);
void darken_encounter_view_color(EncounterDarkenerBody *effect);
void update_player_breath_burst_against_beldo(EncounterBurstBody *effect);
void create_timed_offset_motion_effect(ObjectNodeHeader *unused, s16 duration, s32 offset_x, s32 offset_y,
                                       s32 offset_z);
s32 run_beldo_large_action_script(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void begin_large_beldo_ribbon_knockback(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                        ActorRecord *actor);

void advance_actor_movement_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void emit_multi_form_ring_geometry(MultiFormSegmentRingBody *animation, ObjectPosition *origin,
                                   SpriteFrameState *sprite);
void update_scripted_sword_and_equip_player(ActionOffsetObjectBody *action, ObjectPosition *position);
void start_beldo_transition_script(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor);
void update_beldo_large_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void upload_encounter_palette(void);

void begin_large_beldo_targeted_ribbons(ActorRecord *body, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, ActorRecord *actor);
void create_player_centered_sequence_effect(ActorRecord *unused_actor, ObjectPosition *unused_position,
                                            SpriteFrameState *unused_sprite);
s16 try_beldo_large_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_carried_beldo_large(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

void update_beldo_attack_and_transition_script(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                               ActorRecord *actor);

s16 resolve_beldo_turn_choice(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);

void advance_multi_form_turn_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
void begin_beldo_large_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

struct RadialEffectSegmentBody;
s32 D_8016E450(struct RadialEffectSegmentBody *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 beldo_final_form_spell_direction_frames[];
extern u8 beldo_variant_form_hurt_direction_frames[];
extern u8 beldo_mid_form_hurt_direction_frames[];
extern u8 beldo_final_form_hurt_direction_frames[];
extern u8 beldo_initial_form_defeat_direction_frames[];
extern u8 beldo_variant_form_defeat_direction_frames[];
extern u8 beldo_mid_form_defeat_direction_frames[];
extern u8 beldo_final_form_defeat_direction_frames[];
extern u8 beldo_final_transform_direction_frames[];
extern u8 beldo_initial_transform_direction_frames[];
extern u8 timed_offset_motion_effect_commands[];
struct EncounterScriptStep;
extern struct EncounterScriptStep *beldo_directional_action_scripts[8];
extern struct ActionLogEntry *beldo_directional_log_scripts[8];
extern u8 beldo_script_slide_direction_frames[16];
extern u8 beldo_first_update_pool_script[];
extern struct CdReadCommand beldo_encounter_cd_descriptor;
extern ObjectNodeHeader *beldo_linked_item_effect_object;
extern DungeonItemEntry beldo_script_equip_item_record;

extern SpritePartTexture beldo_overlay_texture_command;
extern u8 beldo_mid_form_idle_variant_direction_frames[];
extern u8 beldo_final_form_idle_variant_direction_frames[];

void animate_encounter_overlay_slide(struct EncounterOverlayBody *transition, struct ObjectPosition *position,
                                     struct SpriteFrameState *unused_sprite);
void update_beldo_shrink_and_exit(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
struct TimedOffsetMotionBody;
struct EncounterCameraBody;

extern ActorActionHandler beldo_large_callbacks[];

/* Functions and data declared for other files. */
s32 get_player_relative_point_octant(ObjectPosition *position);

void advance_multi_form_ring_phase(void);
void advance_blink_effect_phase(void);
/* 0x80170838: advance_blink_effect_phase a second time in the same image; run_beldo_large_action_script calls both */
void advance_blink_effect_phase_second_copy(void);
void face_scripted_kewne_and_snap_to_player(ActorRecord *unused_actor, ObjectPosition *position,
                                            SpriteFrameState *unused_sprite);
void create_scripted_sword_equip_sprite(void);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void update_phase_driven_motion_offset(struct ActorRecord *actor, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);

/* tail.scratch.beldo_large.pose: the form that is drawn. */
enum BeldoForm {
    BELDO_FORM_FIRST = 0, /* form at the start and at the end */
    BELDO_FORM_UNUSED = 1, /* nothing stores it */
    BELDO_FORM_SECOND = 2, /* after the first change of form */
    BELDO_FORM_THIRD = 3, /* after the second change of form */
};

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum BeldoLargeState {
    BELDO_LARGE_STATE_TARGETED_RIBBONS = 0x17, /* three ribbon trails sent at the target */
    BELDO_LARGE_STATE_RIBBON_KNOCK_BACK = 0x18, /* a ribbon to the player that starts the hit reaction and pushes backwards */
};

/* EncounterBurstBody.phase. */
enum EncounterBurstPhase {
    ENCOUNTER_BURST_WAIT = 0, /* wait for the player attack */
    ENCOUNTER_BURST_BRIGHTEN = 1, /* brighten and ramp up */
    ENCOUNTER_BURST_EMIT = 2, /* emit and fade back */
    ENCOUNTER_BURST_REMOVE = 3, /* remove */
};

/* Values of ActorRecord.action_id (Beldo shrink and exit). */
enum BeldoExitPhase {
    /* Face the reference tile and shrink for 120 ticks while shedding six particles per tick */
    BELDO_EFFECT_SHRINK = 0,
    /* Keep shedding particles for 20 ticks, adding sparks every other tick and periodic sound */
    BELDO_EFFECT_PARTICLES_AND_SPARKS = 1,
    /* Emit sparks every other tick and play a sound every eight ticks until the script intervenes */
    BELDO_EFFECT_SPARKS = 2,
    BELDO_ENCOUNTER_TURN_AWAY = 4, /* Turn halfway around in four steps, then set the exit velocity on tick 14 */
    BELDO_ENCOUNTER_MOVE_AWAY = 5, /* Move along the exit heading for six ticks, then stop in phase 6 */
    BELDO_EFFECT_WAIT_FOR_HIDE = 6, /* After moving away, Beldo stays visible and animated until the action changes */
    BELDO_EFFECT_HIDE = 7, /* Hide the sprite and park it at map coordinates (1, 1) */
};

#endif
