#ifndef DUNGEON_MONSTER_MANOEVA_H
#define DUNGEON_MONSTER_MANOEVA_H
struct ObjectPosition;
struct SpriteFrameState;
struct ActorRecord;

/* Prototypes of the functions defined in src/dungeon/monster/manoeva/. */
#include "common.h"
#include "dungeon/monster/manoeva/offset_motion_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_node.h"

/* tail.scratch.manoeva.transform_mode, set at the spawn: what it can turn into. */
enum ManoevaTransformMode {
    MANOEVA_COPY_ACTOR_OR_ITEM = 0, /* the monster ahead or a floor item */
    MANOEVA_COPY_ITEM_ONLY = 1,
    MANOEVA_COPY_NOTHING = 2
};

/* Body allocated by create_terrain_scaled_actor_effect with flags 0x100.
 * Its update sets the corner scales from the wobble phase; its depth-sliced draw callback reads the scales. */
typedef struct ManoevaTerrainEffectBody {
    s16 *owner_facing;
    u8 *owner_action;
    u16 *owner_action_state_flags;
    ObjectNodeHeader *owner_node;
    u8 pad_10[4];
    SpriteFrameState *owner_sprite;
    ObjectPosition *owner_position;
    s16 base_scale;
    s16 expanding;
    s16 wobble_phase;
    struct ManoevaCornerScale {
        s16 cosine_scale, sine_scale;
    } corner[4];
} ManoevaTerrainEffectBody;

/* Actor state dispatch. Callers pass the last argument, but it is unused. */
s32 resolve_manoeva_turn_choice(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 unused_force_state);
typedef struct ManoevaParticleBurstBody {
    /* PAD: Bytes 0x00-0x1F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x20];
    s16 lifetime;
} ManoevaParticleBurstBody;
enum ManoevaTintPhase {
    MANOEVA_TINT_TO_NEUTRAL = 0,
    MANOEVA_TINT_WAIT_FOR_PALETTE_SWITCH = 1,
    MANOEVA_TINT_WAIT_FOR_WATCH_VALUE = 2,
    MANOEVA_TINT_BLACKOUT = 3
};

typedef struct TimedColorTransitionState {
    /* PAD: Bytes 0x00-0x03, 0x08-0x1D keep the body layout. The one routine that uses the record leaves them alone; no
     * reference to that routine was found, and it was not observed in play. */
    u8 pad_00[4];
    u8 *watch;
    u8 pad_08[0x16];
    s16 phase;
} TimedColorTransitionState;

void choose_manoeva_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void spawn_offset_motion_object(ActorRecord *parent_data, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                s16 attachment_id);
void update_manoeva_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void update_manoeva_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

ActorRecord *spawn_manoeva(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

/* Callback entry points. */
void update_manoeva_stand_in_and_restore(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);
void update_manoeva_particle_burst(ManoevaParticleBurstBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);

void create_terrain_scaled_actor_effect(ObjectNodeHeader *source, s16 *facing, u8 *action, u16 *flags);
void launch_manoeva_split_if_allowed(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                     ActorRecord *actor);

/* Functions and data declared for other files. */
void spawn_manoeva_particle_burst(ObjectPosition *origin, SpriteFrameState *source_sprite);

void update_manoeva_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void update_manoeva_transform(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

ObjectNodeHeader *spawn_manoeva_transform_stand_in(ActorRecord *body, ObjectPosition *unused_position,
                                                   SpriteFrameState *sprite, ActorRecord *actor);

void update_manoeva_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_terrain_scaled_actor_effect(struct ManoevaTerrainEffectBody *effect, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

extern u8 dungeon_manoeva_transform_refused_period_message[];
s32 draw_linked_record_chain(OffsetMotionObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler manoeva_callbacks[];

void begin_manoeva_transform(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);

void begin_manoeva_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum ManoevaState {
    MANOEVA_STATE_TRANSFORM = 0x17, /* turn into the actor or item on the tile ahead */
    MANOEVA_STATE_TRANSFORMED = 0x18, /* hidden while the replacement acts; its entry does nothing */
    MANOEVA_STATE_REAPPEAR = 0x19, /* fade in again after the link */
};

/* Sprite groups for the split, attack and attached effects of Manoeva. */
enum ManoevaEffectGroup {
    MANOEVA_FRAGMENT_GROUP = 0x41, /* Use the fragment clip for both the traveling split and loose particles */
    MANOEVA_TRAVEL_GROUP = 0x42, /* Change the flying fragment clip when six travel ticks remain */
    MANOEVA_LAND_GROUP = 0x43, /* Play the landing clip before trying to spawn the new Manoeva */
    MANOEVA_ATTACK_GROUP = 0x44, /* Select the sprite animated by the attack effect */
    MANOEVA_OFFSET_GROUP = 0x45, /* Animate the particle positioned at a sprite attachment */
    MANOEVA_TERRAIN_GROUP = 0x46, /* Select the sprite scaled by the distance to the ground */
};

#endif
