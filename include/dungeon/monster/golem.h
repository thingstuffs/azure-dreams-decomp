#ifndef DUNGEON_MONSTER_GOLEM_H
#define DUNGEON_MONSTER_GOLEM_H

/* Prototypes of the functions defined in src/dungeon/monster/golem/. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"

enum GolemGlowPhase {
    GOLEM_GLOW_PLAY = 0,
    GOLEM_GLOW_HIDDEN = 1,
};

typedef struct CopiedRenderObjectBody {
    s16 phase;
    u16 frames;
    ObjectPosition *owner_position;
    SpriteFrameState *owner_sprite;
} CopiedRenderObjectBody;

/* RandomizedOffsetObjectBody.phase: the free end of the jagged line */
enum GolemLinePhase {
    GOLEM_LINE_BEGIN = 0,
    GOLEM_LINE_FLY_OUT = 1,
    GOLEM_LINE_WHIRL = 2, /* around the target; an attack hits when this ends */
    GOLEM_LINE_RETURN = 3,
    GOLEM_LINE_WAIT = 4, /* until the owner's sprite leaves the frame table of the punch hold */
};

typedef struct RandomizedOffsetObjectBody {
    s16 phase;
    s16 phase_ticks;
    s16 travel_steps;
    s16 elevation_angle;
    s16 azimuth_angle;
    u16 attach_offset_x;
    u16 attach_offset_y;
    s16 attach_offset_z;
    u8 pad_10[0x18];
    Fixed1616 target_x;
    Fixed1616 target_y;
    Fixed1616 target_z;
    s32 unk_34;
    s32 unk_38;
    s32 unk_3C;
    ActorRecord *owner;
    ObjectPosition *owner_position;
    SpriteFrameState *owner_sprite;
    ActorRecord *source_actor;
} RandomizedOffsetObjectBody;

s16 try_golem_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
struct ObjectNodeHeader *create_golem_charge_sprite(ActorRecord *owner, ObjectPosition *origin,
                                                    SpriteFrameState *source_sprite);
s32 begin_golem_charge(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 begin_golem_charged_punch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void update_golem_jump_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_golem_charge_sprite(CopiedRenderObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void draw_randomized_shaded_polylines(ObjectPosition *start_pos, ObjectPosition *end_pos);
struct ObjectNodeHeader *create_golem_punch_line_effect(ActorRecord *actor, ObjectPosition *origin,
                                                        SpriteFrameState *sprite);

void update_golem_turn(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                       ActorRecord *actor);

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 golem_charged_punch_hold_direction_frames[];
s32 consume_golem_charge(ActorRecord *body, ActorRecord *flag_actor);
void walk_golem_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
struct ObjectNodeHeader *create_actor_animation_effect(ActorRecord *unused_actor, ObjectPosition *position,
                                                       SpriteFrameState *sprite);

#include "dungeon/actor/callback.h"
struct ObjectNodeHeader *create_large_animation_effect(ActorRecord *unused_actor, ObjectPosition *position,
                                                       SpriteFrameState *source_sprite);

void begin_golem_idle_pose_after_delay(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
void begin_golem_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_golem_charged_punch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

void update_golem_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void update_golem_punch_line_and_damage(RandomizedOffsetObjectBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite);

extern ActorActionHandler golem_behavior_handlers[];

struct ActorRecord *spawn_golem(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void begin_golem_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum GolemState {
    GOLEM_STATE_IDLE_POSE = 0x17, /* pose when the player has stood in the idle pose */
    GOLEM_STATE_CHARGE = 0x18, /* charge for the punch */
    /* The next special action punches. Moving, waiting, attacking or starting a spell consumes the charge. */
    GOLEM_STATE_CHARGED = 0x19,
    GOLEM_STATE_CHARGED_PUNCH = 0x1A, /* punch whose effect runs up to eight tiles ahead */
};

/* Sprite attachment IDs for effects anchored to Golem. */
enum GolemAttachment {
    GOLEM_EFFECT_ATTACHMENT = 0, /* Anchor spell, impact and copied sprite effects to the main attachment */
    GOLEM_LINE_ATTACHMENT = 3, /* Anchor the charged punch line to the same point on creation and update */
};

#endif
