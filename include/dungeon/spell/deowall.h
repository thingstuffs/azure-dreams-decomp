#ifndef DUNGEON_SPELL_DEOWALL_H
#define DUNGEON_SPELL_DEOWALL_H
struct ObjectPosition;
struct RandomRadialVectorEffectBody;

struct SpriteFrameState;
struct ObjectPosition;
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/position_views.h"

struct StarEdgeEffectBody;
void transform_and_queue_mesh_primitives(struct StarEdgeEffectBody *mesh, struct ObjectPosition *mesh_pos,
                                         struct SpriteFrameState *sprite, s32 depth_bias);
/* Bank callbacks whose definitions precede their users in the file. */
void rotate_point_cloud_until_expired(struct RandomRadialVectorEffectBody *body, struct ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);
void update_fading_effect_animation(struct StarEdgeEffectBody *effect_data, struct ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
struct ProjectileTrailFlashBody;
void update_projectile_trail_flash(struct ProjectileTrailFlashBody *effect, s32 unused, SpriteFrameState *sprite);
s32 draw_chained_mesh_records(struct StarEdgeEffectBody *mesh, ObjectPosition *position, SpriteFrameState *sprite);
struct RandomRadialVectorEffectBody;
struct FixedPosition3D;
s32 project_shaded_points_to_ordering_table(struct RandomRadialVectorEffectBody *points, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);
struct StarSequenceBody;
void update_deowall_star_edges(struct StarSequenceBody *star, ObjectPosition *source_position);
#endif
