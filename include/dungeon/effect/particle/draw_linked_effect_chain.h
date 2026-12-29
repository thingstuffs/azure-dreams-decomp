#ifndef DUNGEON_OVL_19C088C_H
#define DUNGEON_OVL_19C088C_H
#include "dungeon/effect/sprite/directional_entries.h"
#include "shared/vector.h"
#include "shared/vec3s.h"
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

/* How long a sprite has left to fade. The moving sprite starts both counts at five. Both dim in
 * step with the ticks left and are removed at 0. The creator of the gray one is not known. */
typedef struct LinkedSpriteFadeCountdown {
    /* PAD: Bytes 0x00-0x39 keep the body layout. In the moving sprite nothing uses them after the node is cleared; the
     * gray one is read in the source only. */
    u8 pad_00[0x3A];
    s16 ticks_left;
    s16 duration;
} LinkedSpriteFadeCountdown;

typedef struct EntityEffectSequencePrefix {
    u8 pad0[0xC];
    SpriteColor colors[4];
    SpriteColor initial_colors[4];
    u8 pad2C[0xE];
    s16 ticks_left;
    s16 duration;
    s16 sweep_ticks;
    u16 spin_step;
    u8 pad42[0x12];
    Vec3s vertices[4];
    Vec3s sweep[2]; /* displacements of the first edge from the second */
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
    /* get_sprite_attachment_vector writes three halfwords. An SVECTOR pad would overlap timer. */
    Vec3s attachment;
    s16 timer;
    u8 pad34[2];
    s16 direction; /* facing octant at release */
    u8 pad38[2];
    u16 age;
    u8 pad3C[0x18];
    s16 path[8][3]; /* outer and inner XYZ offsets for each of four samples */
    Vec3s base; /* player position at the start of the spell */
} LinkedTrailSpellBody;

#include "sdk/rand.h"
#include "slus.h"

extern const SpriteDirectionSteps rotating_sprite_direction_steps;
#include "dungeon/data.h"

extern const SpriteDirectionSteps linked_effect_octant_offsets[1];
extern SpritePartTexture linked_effect_rotating_particle_command[];
extern SpritePartTexture linked_effect_sprite_command[];
/* Two target sprite commands followed by a flag that records updates from any spell part. */
extern SpritePartTexture linked_effect_target_sprite_commands[2];
extern s16 linked_effect_update_flag[];
void project_vertex_shaded_effect_quad(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *render_state, s16 depth_bias);
s32 draw_linked_effect_chain(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *sprite);
void animate_paired_sprites_by_timer(EntityEffectSequenceBody *body);
void fade_moving_effect(LinkedSpriteFadeCountdown *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void fade_gray_sprite_by_remaining_life(LinkedSpriteFadeCountdown *fadeState, ObjectPosition *unused_position, SpriteFrameState *sprite);
void fade_quad_vertex_colors(EntityEffectSequencePrefix *fade);
void interpolate_quad_geometry_and_fade_colors(EntityEffectSequencePrefix *effect);
void fade_and_rotate_effect_sprite(EntityEffectSequenceBody *effect, s32 unused, SpriteFrameState *sprite);
void rotate_and_fade_timed_sprite(EntityEffectSequencePrefix *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_rotating_directional_sprite(LinkedTrailSpellBody *trail, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z);
void update_wind_cutter_spell(LinkedTrailSpellBody *trail, ObjectPosition *effect_pos,
                              SpriteFrameState *effect_sprite);
#endif
