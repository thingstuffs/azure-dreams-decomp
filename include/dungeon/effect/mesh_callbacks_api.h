#ifndef DUNGEON_EFFECT_MESH_CALLBACKS_API_H
#define DUNGEON_EFFECT_MESH_CALLBACKS_API_H

#include "common.h"

/* Draw callbacks for chains of points, meshes and models. */
struct ObjectPosition;
struct PointRecord;
struct SpriteFrameState;
s32 draw_linked_brightness_points(struct PointRecord *first_point, struct ObjectPosition *first_position,
                                  struct SpriteFrameState *unused_sprite);
struct OrbitingTeleportEffectBody;
int draw_linked_mesh_chain(struct OrbitingTeleportEffectBody *body, struct ObjectPosition *position,
                           struct SpriteFrameState *sprite);
/* The drawing routine of a chain of model nodes; no C definition yet. */
s32 draw_linked_model_chain(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
