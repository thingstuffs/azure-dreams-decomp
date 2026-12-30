#ifndef DUNGEON_SPELL_LOSLEEP_H
#define DUNGEON_SPELL_LOSLEEP_H
#include "shared/sprite_part_command.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "sdk/rand.h"
#include "engine/scene.h"
/* The two draw-area templates use unaligned word transfers. */
typedef GpuRectBuffer PackedGpuRect __attribute__((aligned(1)));

#include "shared/vector.h"

/* Screen position draw_wave_sprite_in_draw_area draws the wave sprite at. */
typedef UnsignedPair16 WaveScreenOrigin;

struct SpritePartCommand;
extern s16 wave_effect_update_flag;
extern const PackedGpuRect wave_texture_rect;
extern const PackedGpuRect wave_source_rect;
extern const UnalignedDirectionSteps wave_direction_steps;
struct CountdownRecord;
struct PointRecord;
struct ProjectileSelf;
struct ParticleState;
struct SpriteFrameState;

void draw_wave_distorted_sprite(WaveScreenOrigin *screen_pos, struct ParticleState *wave, void *source_body,
                                u32 *ordering_table, s32 set_priority_pair);
void draw_wave_sprite_in_draw_area(struct ParticleState *wave, void *source_body, GpuRectBuffer *draw_area,
                                   SignedPair16 *draw_pos, u32 clear_area, s32 set_priority_pair);
void create_random_jitter_child(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness, s16 offset_x,
                                s16 offset_y, s16 offset_z);
void tick_wave_effect_countdown(struct CountdownRecord *countdown);
void update_expanding_wave_impact_effect(struct ParticleState *effect, ObjectPosition *unused_position,
                                         struct SpriteFrameState *sprite);
void update_grayscale_fade(struct ParticleState *particle, s32 unused, struct SpriteFrameState *sprite);
void animate_target_wave_distortion(struct ParticleState *wave, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void update_losleep_spell(struct ProjectileSelf *self, struct ObjectPosition *position,
                          struct SpriteFrameState *sprite);
#endif
