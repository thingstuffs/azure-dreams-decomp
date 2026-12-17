#ifndef DUNGEON_EFFECT_MESH_CALLBACKS_API_H
#define DUNGEON_EFFECT_MESH_CALLBACKS_API_H

#include "common.h"

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
struct PointRecord;
struct SpriteFrameState;
s32 draw_linked_brightness_points(struct PointRecord *start_node, struct ObjectPosition *start_coords);
struct OrbitingTeleportEffectBody;
int draw_linked_mesh_chain(struct OrbitingTeleportEffectBody *body, struct ObjectPosition *value, struct SpriteFrameState *payload);

#endif
