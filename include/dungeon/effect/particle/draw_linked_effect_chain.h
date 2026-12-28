#ifndef DUNGEON_OVL_19C088C_H
#define DUNGEON_OVL_19C088C_H
#include "dungeon/effect/sprite/directional_entries.h"
#include "shared/vector.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "engine/graphics.h"
struct ObjectNodeHeader;

typedef struct RotatingDirectionalSpriteBody {
    /* PAD: Bytes 0x00-0x39 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x3A];
    s16 ticks_left;
    s16 duration;
} RotatingDirectionalSpriteBody;

/* A gray sprite that dims in step with the ticks it has left and is removed at 0. */
typedef struct GrayFadeEffectBody {
    u8 pad_00[0x3A];
    u16 ticks_left;
    s16 duration;
} GrayFadeEffectBody;

typedef struct EntityEffectSequencePrefix {
    u8 pad0[0xC];
    SpriteColor colors[4];
    SpriteColor initial_colors[4];
    u8 pad2C[0xE];
    s16 timer3A;
    s16 timer3C;
    s16 blend_ticks;
    u16 angle_step;
    u8 pad42[0x12];
    s16 path[18];
} EntityEffectSequencePrefix;

typedef struct EntityEffectSequenceBody {
    EntityEffectSequencePrefix prefix;
    u8 pad78[0x12];
    SpritePartTexture sprite_source[2]; /* two texture commands at body +0x8A */
} EntityEffectSequenceBody;

/* The trail spell records the origin and facing used by each rotating sprite. */
typedef struct LinkedTrailSpellBody {
    SpellEffectHeader spell;
    u8 padC[0x20];
    /* get_sprite_attachment_vector writes its result to x, y and z: three halfwords only, without a pad. So the next
     * member stands at +6 and the record cannot hold an SVECTOR here. */
    s16 x;
    s16 y;
    s16 z;
    s16 timer;
    u8 pad34[2];
    s16 direction;
    u8 pad38[2];
    u16 age;
    u8 pad3C[0x18];
    s16 path[8][3]; /* eight points of three coordinates */
    s16 base[3];
} LinkedTrailSpellBody;

#include "sdk/rand.h"
#include "slus.h"

extern const SpriteDirectionSteps rotating_sprite_direction_steps;
void D_800246F0(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/data.h"

extern const SpriteDirectionSteps linked_effect_octant_offsets[1];
extern SpritePartTexture linked_effect_rotating_particle_command[];
extern SpritePartTexture linked_effect_sprite_command[];
/* The two sprite parts of a target effect, then the flag that lets it update. */
typedef struct LinkedTargetSpriteData {
    SpritePartTexture parts[2];
    s16 update_flag;
} LinkedTargetSpriteData;
extern LinkedTargetSpriteData linked_effect_target_sprite_commands;
void project_vertex_shaded_effect_quad(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias);
s32 draw_linked_effect_chain(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *sprite);
void animate_paired_sprites_by_timer(EntityEffectSequenceBody *body);
void fade_moving_effect(RotatingDirectionalSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void fade_gray_sprite_by_remaining_life(GrayFadeEffectBody *fadeState, ObjectPosition *unused_position, SpriteFrameState *sprite);
void fade_quad_vertex_colors(EntityEffectSequencePrefix *fade);
void interpolate_quad_geometry_and_fade_colors(EntityEffectSequencePrefix *effect);
void fade_and_rotate_effect_sprite(EntityEffectSequenceBody *effect, s32 unused, SpriteFrameState *sprite);
void rotate_and_fade_timed_sprite(EntityEffectSequencePrefix *work, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_rotating_directional_sprite(LinkedTrailSpellBody *trail, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z);
void update_wind_cutter_spell(LinkedTrailSpellBody *entity, ObjectPosition *position, SpriteFrameState *saved_data);
extern s16 linked_effect_update_flag[];
#endif
