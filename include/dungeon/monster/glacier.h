#ifndef DUNGEON_MONSTER_GLACIER_H
#define DUNGEON_MONSTER_GLACIER_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Body of the 0x212 node that create_glacier_ice allocates for the ice (update_glacier_ice moves it):
 * its phase and timer, the direction index it advances along, the actor that owns it, the actor nodes it
 * pushes (find_eligible_actor_on_tile and find_wall_or_rock_on_tile return a node) and the tile it works on. */
typedef struct GlacierIceBody {
    u8 pad_00[0x16];
    s16 phase;
    u8 pad_18[2];
    u16 angle_copy;
    s16 direction;
    s16 timer;
    u8 pad_20[6];
    s16 next_tile_blocked;
    ActorRecord *owner;
    struct ObjectNodeHeader *actor_ahead;
    struct ObjectNodeHeader *start_tile_actor;
    SpritePartTexture sprite_source;
    u8 pad_40[0xC];
    s8 tile_x;
    s8 tile_y;
} GlacierIceBody;

/* Glacier's 0x212 particles share the countdown and motion. Only the growing breath particles use
 * contacted_ground and animation_tick. The two kinds spawned by the ice leave 0x00-0x1D and 0x20-0x4F unused. */
typedef struct CollidingSpriteParticleBody {
    u8 unk_00[0x14];
    s16 contacted_ground;
    u8 unk_16[0x8];
    s16 remaining;
    u16 animation_tick;
    u8 unk_22[0x2E];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} CollidingSpriteParticleBody;

/* Glacier's idle frames. When the timer expires, Glacier switches frames and tries to create the depth-adjusted
 * sprite. */
extern u8 glacier_direction_frames[];

void update_glacier_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_glacier_create_ice(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation,
                               ActorRecord *entity);

void update_glacier_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

void update_glacier_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
void update_particle_with_collision(CollidingSpriteParticleBody *motion, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void update_glacier_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void update_glacier_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void begin_glacier_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void spawn_brief_directional_particle(GlacierIceBody *ice, ObjectPosition *origin, SpriteFrameState *unused_sprite);
void spawn_directional_particle(GlacierIceBody *ice, ObjectPosition *origin, SpriteFrameState *unused_sprite);

struct ObjectNodeHeader *find_eligible_actor_on_tile(ActorRecord *cursor, s32 wanted_x, s32 wanted_y,
                                                     s32 height_center);

void grow_terrain_colliding_sprite(CollidingSpriteParticleBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);

void glacier_object_callback_2(GlacierIceBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern ActorActionHandler glacier_callbacks[];

struct ObjectNodeHeader *find_wall_or_rock_on_tile(ActorRecord *body, u16 wanted_x, u16 wanted_y, s16 range_center);
void create_glacier_ice(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite);

/* Sprite attachment IDs used by Glacier to place effects. */
enum GlacierAttachment {
    GLACIER_SPELL_ATTACHMENT = 0, /* Place the spell effect at the casting sprite offset */
    GLACIER_BREATH_ATTACHMENT = 1, /* Start cold particles at the breath attachment before adding jitter */
    GLACIER_DEPTH_ATTACHMENT = 0xF, /* Place the hidden depth sprite during the alternate idle animation */
};

#endif
