#ifndef DUNGEON_MONSTER_BELDO_LARGE_H
#define DUNGEON_MONSTER_BELDO_LARGE_H

/* Prototypes of the functions defined in src/dungeon/monster/beldo_large/. */
#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"

extern s8 encounter_cd_ready;
extern u16 encounter_image_load_commands[8];

#include "shared/sprite_part_command.h"

extern SpritePartTexture encounter_overlay_part_command;


/* State shared by encounter overlay construction and its slide callback. */
typedef struct EncounterOverlayBody {
    u8 pad_00[0x12];
    u16 phase;
    u8 pad_14[0x4];
    u16 slide_timer;
    u8 pad_1A[0x2];
    s16 variant;
    u8 pad_1E[0xA];
    SpritePartTexture command;
} EncounterOverlayBody;

/* create_encounter_view_darkener attaches the copied command to its sprite. */
typedef struct EncounterDarkenerBody {
    /* PAD: Bytes 0x00-0x27 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x28];
    SpritePartTexture command;
} EncounterDarkenerBody;

/* Body fields observed across the single multi-form segment ring generation. */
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

/* Callback state initialized by create_action_offset_object. */
typedef struct ActionOffsetObjectBody {
    /* PAD: Bytes 0x00-0x11, 0x14-0x23, 0x28-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x12];
    s16 phase; /* 0: follow the script node; 3: send the message and retire */
    u8 pad_14[0x10];
    void *source_data;
    u8 pad_28[0x30];
    s8 tile_x;
    s8 tile_y;
} ActionOffsetObjectBody;

/* Motion state, source link, tile coordinates, and height accumulator for the linked encounter object. */
typedef struct LinkedObjectPositionBody {
    /* PAD: The 82 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[0x4];
    u16 elapsed_frames;
    u8 pad_1A[0xA];
    void *source_data;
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
    u16 frame;
} SecondaryEncounterObjectBody;

/* Phase, frame count and launch velocity for the installed player-centered emitter. */
typedef struct PlayerCenteredSequenceEffectBody {
    /* PAD: The 84 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[4];
    s16 frame;
    u8 pad_1A[0xE];
    SpritePartTexture initial_data;
    u8 pad_34[0x30];
    s32 launch_velocity;
} PlayerCenteredSequenceEffectBody;
/* Body of the burst effect that create_encounter_actor_object starts (allocate_flagged_object_node(0x112), the
 * update callback update_beldo_particle_burst, drawn through project_sprite_chain). */
typedef struct EncounterBurstBody {
    /* PAD: Bytes 0x00-0x11, 0x14-0x17 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x12];
    s16 phase; /* 0 waits for the ring anchor actor's action 0x11, 1 brightens the reference tile and ramps the particle
                * emission, 2 emits the projectile bursts and fades the tile back, 3 removes the node; each of 0, 1 and
                * 2 ends by adding one */
    u8 pad_14[0x4];
    s16 ticks; /* ticks spent in the current phase: the creator and the ends of phases 0 and 1 clear it, phases 1 and
                * 2 count it up */
} EncounterBurstBody;
extern ObjectNodeHeader *beldo_camera_object;

extern ObjectNodeHeader *secondary_encounter_object;

/* Both the constructor and phase loop visit sixteen node slots. */
extern ObjectNodeHeader *multi_form_ring_segments[16];

extern ObjectNodeHeader *encounter_offset_object;

void create_multi_form_segment_ring(ObjectPosition *origin);
void advance_linked_actor_motion_script(ActorRecord *state_in, ObjectPosition *motion_in, struct SpriteFrameState *sprite_in);




void update_actor_callbacks_and_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_vertical_motion_and_effect(LinkedObjectPositionBody *motion, ObjectPosition *position, SpriteFrameState *effect);
void *prepare_encounter_resource_descriptor(s32 input_value);
void register_encounter_cd_callbacks(s32 input_value);

/* Callback entry points. */
void advance_timed_blink_effect(SecondaryEncounterObjectBody *state_data, ObjectPosition *unused, SpriteFrameState *color_data);
void darken_encounter_view_color(EncounterDarkenerBody *effect);
void update_beldo_particle_burst(EncounterBurstBody *effect);
void create_timed_offset_motion_effect(ObjectNodeHeader *unused, s16 duration, s32 offset_x, s32 offset_y, s32 offset_z);
s32 run_beldo_large_action_script(ActorRecord *entity, ObjectPosition *action_value, SpriteFrameState *aux);
void start_actor_directional_action(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);

void advance_actor_movement_step(ActorRecord *movement_in, ObjectPosition *action_ctx, SpriteFrameState *position, ActorRecord *actor);
void emit_multi_form_ring_geometry(MultiFormSegmentRingBody *animation, ObjectPosition *origin, SpriteFrameState *sprite);
void initialize_action_offset_and_notify(ActionOffsetObjectBody *action, ObjectPosition *position);
void resume_multi_form_actor_control(ActorRecord *controller, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *active_object);
void update_multi_form_actor_control(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void upload_encounter_texture(void);

void complete_actor_facing_action(ActorRecord *entity, ObjectPosition *unused_1, SpriteFrameState *unused_sprite, ActorRecord *target);
void create_player_centered_sequence_effect(ActorRecord *unused_sequence, ObjectPosition *unused_transform, SpriteFrameState *unused_sprite);
s32 try_actor_attack(ActorRecord *action_state, ObjectPosition *action_id, SpriteFrameState *target, ActorRecord *actor);

void update_multi_form_actor_movement(ActorRecord *object, ObjectPosition *update_param, SpriteFrameState *state, ActorRecord *input);

void advance_actor_transition_sequence(ActorRecord *state_arg, ObjectPosition *work_arg, SpriteFrameState *sprite, ActorRecord *ctx_arg);

s32 resolve_actor_movement_action(ActorRecord *entity, ObjectPosition *action_ctx, SpriteFrameState *position, s32 force_move);

void advance_multi_form_turn_path(ActorRecord *actor, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *movement);
void start_actor_attack(ActorRecord *action_state, ObjectPosition *check_arg, SpriteFrameState *sprite, ActorRecord *entity);

struct RadialEffectSegmentBody;
s32 D_8016E450(struct RadialEffectSegmentBody *, struct ObjectPosition *, struct SpriteFrameState *);
struct RibbonSegmentBody;
void D_8016E4A4(struct RibbonSegmentBody *);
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
extern u8 *beldo_directional_log_scripts[8];
extern u8 beldo_script_slide_direction_frames[16];
extern u8 beldo_first_update_pool_script[];
extern s32 beldo_encounter_cd_descriptor;
extern void *beldo_linked_item_effect_object;
extern u8 beldo_script_equip_item_record[];

extern u8 D_04816000;
extern SpritePartTexture beldo_overlay_texture_command;
extern u8 beldo_large_frame_set_12[];
extern u8 beldo_large_frame_set_9[];

void D_8016F99C(EncounterOverlayBody *overlay, ObjectPosition *position);
void D_8016FC4C(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
struct TimedOffsetMotionBody;
void D_80170BB0(struct TimedOffsetMotionBody *body, ObjectPosition *position, SpriteFrameState *sprite);
struct EncounterCameraBody;
void D_801717A8(struct EncounterCameraBody *camera);

extern ActorActionHandler beldo_large_callbacks[];

/* Functions and data declared for other files. */
s32 get_player_relative_point_octant(ObjectPosition *target);

void advance_multi_form_ring_phase(void);
void advance_secondary_object_state(void);
void apply_script_direction_record(ActorRecord *unused_0, ObjectPosition *record, SpriteFrameState *unused_2);
void create_action_offset_object(void);
s16 func_8016F428(void *arg);
void func_8016ECFC(void);
void func_80170838(void);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void update_phase_driven_motion_offset(struct ActorRecord *state, struct ObjectPosition *output, struct SpriteFrameState *sprite);

/* update_multi_form_actor_control at 0x8016A36C. */
void beldo_large_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Called on the two linked actors before their node updates are disabled. */
void func_80164BA4(ActorRecord *actor);

#endif
