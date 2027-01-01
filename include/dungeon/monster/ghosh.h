#ifndef DUNGEON_MONSTER_GHOSH_H
#define DUNGEON_MONSTER_GHOSH_H
#include "shared/sprite_part_command.h"
struct ActorRecord;

#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "shared/fade_effect.h"

extern SpritePartTexture ghosh_sprite_payload_template;

/* Ghosh reads ghosh_script_cursor and Selfi reads ghosh_command_stream. Both stop on a zero
 * action byte before reading the repeat limit. A limit of zero runs a nonzero command once. */
typedef struct GhoshScriptStep {
    u8 repeat_limit;
    u8 action_and_facing;
} GhoshScriptStep;

extern GhoshScriptStep *ghosh_script_cursor;
extern s16 ghosh_script_repeat_count;
extern GhoshScriptStep *ghosh_command_stream;
extern u16 ghosh_command_ticks;
extern struct ActionLogEntry ghosh_boss_script_log_data[2];

/* Signed tile steps used for item velocity and the landing tile. */
extern SignedPair16 ghosh_effect_direction_offsets[8];

/* ActorRecord.action_id in update_scripted_actor_motion: the U-Boat in the scene with Ghosh.
 * advance_ghosh_script_step ends the steps that wait for the scene. */
enum GhoshSceneStep {
    GHOSH_SCENE_WAIT = 0, /* 31 updates, one second */
    GHOSH_SCENE_SLIDE_LEFT = 1,
    GHOSH_SCENE_HIDDEN = 2, /* until the scene goes on */
    GHOSH_SCENE_APPEAR = 3,
    GHOSH_SCENE_HOLD = 4, /* until the scene goes on */
    GHOSH_SCENE_SURFACE = 5,
    GHOSH_SCENE_END_SURFACE = 6,
    GHOSH_SCENE_RISE = 7,
    GHOSH_SCENE_HOVER = 8, /* until the scene goes on */
    GHOSH_SCENE_SET_OFF = 9,
    GHOSH_SCENE_FLY_PATH = 10, /* along ghosh_motion_path */
    GHOSH_SCENE_LEAVE_PATH = 11,
    GHOSH_SCENE_LOOK_ROUND = 12,
    GHOSH_SCENE_HOVER_AGAIN = 13, /* until the scene goes on */
    GHOSH_SCENE_SET_DRIVE_FRAMES = 14,
    GHOSH_SCENE_GET_READY = 15,
    GHOSH_SCENE_CHARGE = 16, /* two blows are shown before the turn back */
    GHOSH_SCENE_TUMBLE_BACK = 17, /* thrown back, spinning */
    GHOSH_SCENE_LIE = 18,
    GHOSH_SCENE_DIVE = 19,
    GHOSH_SCENE_GONE = 20
};

/* ConditionalSourceEffectBody.phase */
enum GhoshItemPhase {
    GHOSH_ITEM_FLY = 0, /* Fly until less than 16 units above the floor, then snap to it. */
    GHOSH_ITEM_SETTLE = 1, /* Slide to the selected floor tile and try to place the item. */
    GHOSH_ITEM_LOSE = 2, /* there is no free place: falls and shrinks */
    GHOSH_ITEM_WAIT = 3, /* hidden for 56 ticks */
};

/* Motion, item payload, and owner state carried by the two linked Ghosh effects. */
typedef struct ConditionalSourceEffectBody {
    u8 pad_00[0x12];
    s16 phase;
    s16 settle_started;
    u8 pad_16[0x2];
    s16 direction;
    s16 phase_timer;
    u8 pad_1C[0x8];
    ActorRecord *owner;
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

/* Where the approach to the player limits the turns, only the first three headings of the search are accepted. */
#define GHOSH_NEAR_TURN_TRIES 3

/* The script selector sets this halfword and the end command clears it. */
#define GHOSH_COMMAND_ACTIVE(boss) ((boss)->tail.scratch.ghosh_boss.script_active)

/* Directional frames for Selfi's normal stance and Ghosh's recoil. */
extern u8 ghosh_selfi_direction_frames[];
extern u8 ghosh_hurt_direction_frames[];

void create_directional_child_effect(ActorRecord *parent_data, ObjectPosition *source_pos,
                                     SpriteFrameState *sprite_template);
void create_ghosh_spread_particle(ObjectNodeHeader *parent, s16 angle, s32 color, s32 unused, s16 spread_mode);
void release_scripted_actor(void);

void update_selfi_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_ghosh_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_selfi_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);

void update_ghosh_trail_fade(DampedFadeBody *fade, ObjectPosition *position);

/* Callback entry points. */
typedef struct GhoshBrightenBody {
    /* The brighten callback leaves the cleared bytes before the template unused. */
    u8 pad_00[0x2C];
    SpritePartTexture sprite_data;
} GhoshBrightenBody;

struct GhoshFadeMessageBody;
void brighten_scene_tint(GhoshBrightenBody *effect, ObjectPosition *unused_position,
                         SpriteFrameState *unused_sprite);
void fade_scene_for_message(struct GhoshFadeMessageBody *effect, ObjectPosition *unused_position,
                            SpriteFrameState *unused_sprite);
void select_player_frame_for_facing(void *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);
void update_object_motion_and_landing(ConditionalSourceEffectBody *motion, ObjectPosition *position,
                                      SpriteFrameState *sprite);

/* install_selfi_action_handler.c and its imports. */
void install_selfi_action_handler(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                  ActorRecord *flag_owner);

void choose_selfi_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                       ActorRecord *actor);
void create_scene_brighten_effect(void);
void spawn_rising_trail_emitter(void);
struct GhoshTrailEmitterBody;
void update_rising_trail_emitter(struct GhoshTrailEmitterBody *body, ObjectPosition *position);

void begin_ghosh_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void clear_actor_pending_update_markers(ActorRecord *actor);
void clear_actor_action_markers(ActorRecord *actor);
void update_selfi_hop(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                      struct ActorRecord *actor);

void create_fade_message_effect(void);
struct ActorRecord *spawn_selfi(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void create_burst_above_selfi(void);
void create_ghosh_pulunpa_actor(u16 x, u16 y, s32 z);
struct GhoshTrailEmitterBody;
void update_cascading_trail_emitter(struct GhoshTrailEmitterBody *body);

s32 execute_actor_script_command(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

void advance_entity_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

s16 resolve_ghosh_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);

void update_main_actor_action_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);

void resume_ghosh_action_when_idle(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor);

struct GhoshTrackedFadeBody;
void create_tracked_fade_sprite(ActorRecord *owner, ObjectPosition *source_pos, SpriteFrameState *unused_sprite);
void spin_and_fade_u_boat_effect(struct GhoshTrackedFadeBody *effect, ObjectPosition *position,
                                 SpriteFrameState *sprite);
void update_scripted_actor_motion(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

void create_fixed_offset_effect_sprite(ActorRecord *unused_actor, ObjectPosition *origin,
                                       SpriteFrameState *unused_sprite);

void sync_u_boat_child_sprite_with_parent(ActorRecord *actor_arg, ObjectPosition *position_arg,
                                          SpriteFrameState *sprite_arg);
s32 read_or_increment_second_capped_counter(s32 read_only);

extern u8 ghosh_boss_flag_event_script[9];
extern u8 ghosh_encounter_end_script[16];
extern u8 ghosh_player_low_hp_script[];
/* X and Y are added to byte tile coordinates relative to reference_tile_object. */
typedef struct GhoshActorTileOffsets {
    struct GhoshActorTileStep {
        u8 dx, dy;
    } tile[6];
} __attribute__((packed)) GhoshActorTileOffsets;

typedef struct GhoshBossTileOffsets {
    struct GhoshBossTileStep {
        u8 dx, dy;
    } tile[12];
} GhoshBossTileOffsets;

extern GhoshBossTileOffsets ghosh_boss_tile_offsets[];
extern u8 ghosh_sleep_enter_direction_frames[];
extern u8 ghosh_wake_direction_frames[];
extern u8 ghosh_attack_direction_frames[];
extern u8 ghosh_spell_direction_frames[];
extern u8 ghosh_defeat_direction_frames[];
extern struct ActionLogEntry *ghosh_direction_log_scripts[8];
extern GhoshScriptStep ghosh_default_action_script[];
extern GhoshScriptStep *ghosh_encounter_action_scripts[];
extern GhoshScriptStep *ghosh_direction_action_scripts[];
extern u8 ghosh_boss_hurt_direction_frames[];
extern u8 ghosh_command_e8_d8_frames[];
extern SpritePartCommand ghosh_tracked_fade_sprite_source[];
extern u8 ghosh_retreat_fade_direction_frames[9];
extern GhoshScriptStep ghosh_boss_default_command_stream[];
extern GhoshScriptStep *ghosh_boss_command_scripts[];

extern SpritePartCommand ghosh_dropped_item_sprite_source;
extern u8 dungeon_ghosh_fight_banner_message[];
extern ActorActionHandler ghosh_callbacks[256];

struct GhoshSideSpriteBody;
s32 start_actor_fade_effect(void);
struct ObjectPosition;
void update_rising_trail_rgb_fade(struct DampedFadeBody *fade, struct ObjectPosition *position);
struct GhoshOverheadBurstBody;
void update_dual_variant_burst_emitter(struct GhoshOverheadBurstBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite);
extern ActorActionHandler ghosh_selfi_action_handlers[];

void create_offset_sprite_by_variant(ObjectPosition *origin, s16 x_offset, s16 y_offset, s16 z_offset, s16 variant);
void create_random_velocity_particle(ObjectPosition *position, s32 x_offset, s32 y_offset, s32 z_offset);

void spawn_jittered_trail_particle(ObjectNodeHeader *parent, s32 color, s16 fade_steps, s16 mode_in);
s16 resolve_selfi_turn_choice(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s16 force_move);
s32 advance_selfi_command_stream(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
void tick_scaled_rgb_fade(struct DampedFadeBody *fade, struct ObjectPosition *position);

/* The variant argument of create_offset_sprite_by_variant selects an impact sprite table. */
enum GhoshImpactVariant {
    GHOSH_IMPACT_DEFAULT = 0, /* Use effect_sprite_sources when the charge turns back */
    GHOSH_IMPACT_RISING = 1, /* Use rising_sprite_entries for the earlier blow during the charge */
};

/* The spread_mode argument of create_ghosh_spread_particle sets horizontal jitter. */
enum GhoshSpreadMode {
    GHOSH_SPREAD_WIDE = 0, /* Give wake particles the wider range of sideways velocities */
    GHOSH_SPREAD_NARROW = 1, /* Half the horizontal jitter, while the charge is prepared and runs */
};

/* The mode_in argument of spawn_jittered_trail_particle selects jitter and a fade callback. */
enum GhoshTrailMode {
    GHOSH_TRAIL_DRIFT = 0, /* Use small jitter and lower the fading particle one unit per tick */
    GHOSH_TRAIL_FALL = 1, /* Use wide jitter and lower the fading particle two units per tick */
    GHOSH_TRAIL_RISE = 2, /* Use wide jitter and raise the particle as its color fades */
};

#endif
