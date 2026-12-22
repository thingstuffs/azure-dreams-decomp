#ifndef DUNGEON_MONSTER_MANOEVA_H
#define DUNGEON_MONSTER_MANOEVA_H
struct ActorRecord;

/* Prototypes of the functions defined in src/dungeon/monster/manoeva/. */
#include "common.h"
#include "dungeon/monster/manoeva/offset_motion_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/object_node.h"

/* Body allocated by create_terrain_scaled_actor_effect with flags 0x100.
 * Its update and depth-sliced draw callbacks share these scale and phase slots. */
typedef struct ManoevaTerrainEffectBody {
    s16 *owner_facing;
    u8 *owner_action;
    u16 *owner_action_flags;
    ObjectNodeHeader *owner_node;
    u8 pad_10[4];
    SpriteFrameState *owner_sprite;
    ObjectPosition *owner_position;
    s16 base_scale;
    s16 expanding;
    s16 wobble_phase;
    s16 corner0_scale_x;
    s16 corner0_scale_y;
    s16 corner1_scale_x;
    s16 corner1_scale_y;
    s16 corner2_scale_x;
    s16 corner2_scale_y;
    s16 corner3_scale_x;
    s16 corner3_scale_y;
} ManoevaTerrainEffectBody;

/* Actor state dispatch. Callers pass the last argument, but it is unused. */
s32 dispatch_actor_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_force_state);
typedef struct ManoevaParticleBurstBody {
    /* PAD: Bytes 0x00-0x1F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x20];
    s16 lifetime;
} ManoevaParticleBurstBody;
typedef struct TimedColorTransitionState {
    u8 pad_00[4];
    u8 *watch;
    u8 pad_08[0x16];
    s16 phase;
} TimedColorTransitionState;

void advance_actor_turn_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void spawn_offset_motion_object(ActorRecord *parent_data, ObjectPosition *origin, SpriteFrameState *source_sprite, s16 position_index);
void update_manoeva_actor_callbacks_and_floor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);








void advance_actor_sprite_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

ActorRecord *spawn_manoeva(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Callback entry points. */
void transfer_linked_object_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_manoeva_particle_burst(ManoevaParticleBurstBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

void create_terrain_scaled_actor_effect(ObjectNodeHeader *source, s16 *facing, u8 *action, u16 *flags);
void create_knockback_travel_object(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *source_sprite, ActorRecord *actor);

/* Functions and data declared for other files. */
void spawn_manoeva_particle_burst(ObjectPosition *origin, SpriteFrameState *source_sprite);

s32 draw_linked_record_chain(OffsetMotionObjectBody *record_data, ObjectPosition *position, SpriteFrameState *sprite);

void update_actor_item_use_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_actor_target_effect_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

ObjectNodeHeader *spawn_manoeva_from_record(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

void update_manoeva_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
void update_terrain_scaled_actor_effect(struct ManoevaTerrainEffectBody *effect, MovingPosition *out_position, SpriteFrameState *sprite);


extern u8 dungeon_manoeva_transform_refused_period_message[];
void D_80175C60(OffsetMotionObjectBody *object, ObjectPosition *motion, SpriteFrameState *sprite);
s32 D_80175D74(OffsetMotionObjectBody *object, ObjectPosition *motion, SpriteFrameState *sprite);

extern ActorActionHandler manoeva_callbacks[];

void begin_manoeva_action_23(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *entity);

void manoeva_action_resume_address(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);

s32 D_80175540(ManoevaTerrainEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

void initialize_directional_state_sprite(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum ManoevaState {
    MANOEVA_STATE_TRANSFORM = 0x17, /* turn into the actor or item on the tile ahead */
    MANOEVA_STATE_TRANSFORMED = 0x18, /* hidden while the replacement acts; its entry does nothing */
    MANOEVA_STATE_REAPPEAR = 0x19, /* fade in again after the link */
};

#endif
