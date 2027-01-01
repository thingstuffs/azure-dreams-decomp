#ifndef TOWN_MAP_EFFECT_H
#define TOWN_MAP_EFFECT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_scratch.h"

struct SpriteFrameState;

/* initialize_effect_with_child_sprites.c */
void init_effect_with_child_sprites(TownObjectRecord *parent, ObjectPosition *position,
                                    struct SpriteFrameState *unused_sprite);

/* initialize_effect_with_random_angle.c */
void init_effect_with_random_angle(struct TownObjectRecord *effect, ObjectPosition *position,
                                   struct SpriteFrameState *unused_sprite);

/* initialize_random_particle_effect.c */
void init_random_particle_effect(struct TownObjectRecord *parent_core, ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite);

/* no_op_effect_callback.c */
void noop_effect_callback(void);

/* no_op_secondary_effect_callback.c */
void noop_secondary_effect_callback(TownObjectRecord *unused_object, ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);

/* shaded_quad_rings.c */
void update_projected_effect_points(SpriteLinkedScratch *ring, s32 phase, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void map_particle_child_update_address(TownObjectRecord *body, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);

#endif
