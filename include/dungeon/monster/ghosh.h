#ifndef DUNGEON_MONSTER_GHOSH_H
#define DUNGEON_MONSTER_GHOSH_H
struct ActorRecord;

#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/unaligned_word.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"

/* Twelve copied sprite-source bytes; aggregate alignment remains one byte. */
typedef struct GhoshSpriteTemplate {
    u8 bytes[12];
} GhoshSpriteTemplate;

extern GhoshSpriteTemplate ghosh_sprite_payload_template;

/* Byte-command streams and their halfword repeat counters. */
extern u8 *ghosh_script_cursor;
extern s16 ghosh_script_repeat_count;
extern u8 *ghosh_command_stream;
extern u16 ghosh_command_ticks;
extern Unaligned32 ghosh_boss_script_log_data;

/* Signed tile steps used for item velocity and the landing tile. */
extern SignedPair16 ghosh_effect_direction_offsets[8];

/* Motion, item payload, and owner state carried by the two linked Ghosh effects. */
typedef struct ConditionalSourceEffectBody {
    u8 pad_00[0x12];
    s16 phase;
    s16 settle_started;
    u8 pad_16[0x2];
    s16 direction;
    u16 phase_timer;
    u8 pad_1C[0x8];
    void *owner;
    u8 pad_28[0x1C];
    u8 item_subtype;
    u8 item_kind;
    u8 item_amount;
    u8 item_flags;
    s8 tile_x;
    s8 tile_y;
    u8 pad_4A[0x2];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} ConditionalSourceEffectBody;

extern ObjectNodeHeader *ghosh_scripted_actor;

extern ObjectNodeHeader *ghosh_pulunpa_node;

extern ObjectNodeHeader *ghosh_actor_node;

extern ObjectNodeHeader *ghosh_side_sprite_node;

extern ObjectNodeHeader *ghosh_boss_node;

/* The script selector sets this halfword and the end command clears it. */
#define GHOSH_COMMAND_ACTIVE(boss) ((boss)->tail.scratch.ghosh_boss.script_active)

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 ghosh_direction_frames[];
extern u8 ghosh_ready_action_frames[];

void create_directional_child_effect(ActorRecord *parent_data, ObjectPosition *source_pos, SpriteFrameState *sprite_template);
void create_ghosh_spread_particle(ObjectNodeHeader *source, s16 angle, s32 initial_value, s32 unused, s16 spread_mode);
void release_scripted_ghosh_actor(void);


void update_boss_actor_action(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);



void update_ghosh_actor(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);
void update_boss_actor_movement(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite);

typedef struct GhoshTrailFade {
    SpriteColor initial_color;
    SpriteColor scaled;
    s32 color;
    u8 pad0C[8];
    u16 spread_angle;
    u8 pad16[0x1C];
    s16 steps;
    s16 divisor;
} GhoshTrailFade;

void advance_ghosh_trail_fade(GhoshTrailFade *fade, ObjectPosition *position);

/* Callback entry points. */
typedef struct GhoshBrightenBody {
    u8 pad_00[0x2C];
    GhoshSpriteTemplate sprite_source;
} GhoshBrightenBody;

void brighten_scene_tint(GhoshBrightenBody *effect);
struct GhoshFadeMessageBody;
void fade_scene_for_message(struct GhoshFadeMessageBody *effect);
void select_boss_direction_frame(void *record_data);
struct S_8016E528_2;
void update_object_motion_and_landing(ConditionalSourceEffectBody *motion, ObjectPosition *position, SpriteFrameState *object);

/* begin_ghosh_front_attack.c and its imports. */
s32 get_actor_height_difference(ActorRecord *left_record, ActorRecord *right_record); /* callers here use the full return register */
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
void install_boss_action_handler(ActorRecord *object, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *flag_owner);

void advance_boss_actor_movement_state(ActorRecord *move_state, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *actor);
void create_scene_brighten_effect(void);
void spawn_rising_trail_emitter(void);
struct GhoshTrailEmitterBody;
void update_rising_trail_emitter(struct GhoshTrailEmitterBody *record_data, ObjectPosition *state);

void begin_ghosh_directional_attack(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *effect_context, ActorRecord *actor);
void clear_actor_pending_update_markers(ActorRecord *state);
void clear_actor_action_markers(ActorRecord *state);
void update_boss_timed_animation(struct ActorRecord *actor, ObjectPosition *transform, SpriteFrameState *animation, struct ActorRecord *motion);

void create_fade_message_effect(void);
void *allocate_boss_actor(s16 mode, s16 config_24, s16 config_25, s16 config_0a);
void create_sprite_above_boss(void);
void create_ghosh_pulunpa_actor(u16 x, u16 y, s32 z);
struct GhoshTrailEmitterBody;
void update_cascading_trail_emitter(struct GhoshTrailEmitterBody *record_data);

s32 execute_actor_script_command(ActorRecord *actor_arg, ObjectPosition *action_context, SpriteFrameState *sprite_arg);

void advance_entity_along_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *path);

s32 dispatch_actor_action_phase(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_action);

void update_main_actor_action_and_facing(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *map_actor, ActorRecord *entity);

void resume_ghosh_action_when_idle(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);

struct GhoshTrackedFadeBody;
void create_tracked_fade_sprite(ActorRecord *owner, ObjectPosition *source_pos, SpriteFrameState *unused);
void update_boss_effect_growth(struct GhoshTrackedFadeBody *effect, ObjectPosition *position, SpriteFrameState *transform);
void advance_scripted_actor_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);

void create_fixed_offset_effect_sprite(void *unused, ObjectPosition *origin, SpriteFrameState *unused_sprite);

void update_boss_actor_direction_state(ActorRecord *actor_arg, ObjectPosition *position_arg, SpriteFrameState *sprite_arg);
s32 read_or_increment_second_capped_counter(s32 read_only);

extern u8 ghosh_boss_flag_event_script[9];
extern u8 ghosh_encounter_end_script[16];
extern u8 ghosh_player_low_hp_script[];
/* X and Y are added to byte tile coordinates relative to reference_tile_object. */
typedef struct GhoshActorTileOffsets {
    u8 tile[6][2];
} __attribute__((packed)) GhoshActorTileOffsets;

typedef struct GhoshBossTileOffsets {
    u8 tile[12][2];
} GhoshBossTileOffsets;

extern GhoshActorTileOffsets ghosh_actor_tile_offsets[];
extern GhoshBossTileOffsets ghosh_boss_tile_offsets[];
extern u8 ghosh_sleep_enter_direction_frames[];
extern u8 ghosh_wake_direction_frames[];
extern u8 ghosh_attack_direction_frames[];
extern u8 ghosh_spell_direction_frames[];
extern u8 ghosh_defeat_direction_frames[];
extern u8 *ghosh_direction_log_scripts[8];
extern u8 ghosh_default_action_script[];
extern u8 *ghosh_encounter_action_scripts[];
extern u8 *ghosh_direction_action_scripts[];
extern u8 ghosh_boss_hurt_direction_frames[];
extern u8 D_80174A9C[];
extern u8 ghosh_tracked_fade_sprite_source[];
extern u8 ghosh_retreat_fade_direction_frames[9];
extern u8 ghosh_boss_default_command_stream[];
extern u8 *ghosh_boss_command_scripts[];

extern u8 ghosh_dropped_item_sprite_source;
extern u8 dungeon_ghosh_fight_banner_message[];
extern ActorActionHandler ghosh_callbacks[256];

struct GhoshSideSpriteBody;
void D_8016E300(struct GhoshSideSpriteBody *body, ObjectPosition *position);
s32 D_8016EEBC(void);
void D_80171CC0(GhoshTrailFade *fade, ObjectPosition *position);
void D_80171E60(GhoshTrailFade *fade, ObjectPosition *position);
struct GhoshOverheadBurstBody;
void D_801723D0(struct GhoshOverheadBurstBody *body, ObjectPosition *position, SpriteFrameState *sprite);
extern ActorActionHandler ghosh_action_handlers[];

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void create_offset_sprite_by_variant(ObjectPosition *origin, s16 x_offset, s16 y_offset, s16 z_offset, s16 variant);
void create_random_velocity_particle(ObjectPosition *position, s32 x_offset, s32 y_offset, s32 z_offset);

void spawn_jittered_trail_particle(ObjectNodeHeader *parent, s32 state_value, s16 tail_value_in, s16 mode_in);
s32 update_boss_action_result(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s16 force_action);
s32 advance_boss_command_stream(ActorRecord *object_arg, ObjectPosition *context_arg, SpriteFrameState *entity_arg);
void func_80170D60(void *destination, s32 unused, SpriteFrameState *source);
void func_801718E4(u8 *effect, s32 *motion);
void func_80173ED0(void);
void func_80170CE0(void);

#endif
