#ifndef TOWN_PERSON_POSITION_H
#define TOWN_PERSON_POSITION_H

#include "common.h"
struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;

short query_ground_height(const struct ObjectPosition *position);
#include "town/person/motion.h"

/* Person placement relative to other objects, target movement and heading calculations. */
#include "shared/vector.h"
void place_at_linked_object_offset(struct TownObjectRecord *object, struct ObjectPosition *out_pos);

void move_position_toward_target(struct TownObjectRecord *object, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

/* ease_reaction_position_with_vertical_offset.c */
void ease_reaction_position_with_vertical_offset(struct TownObjectRecord *object, struct ObjectPosition *position);

s16 get_heading_to_point(s32 x, s32 y, struct ObjectPosition *origin);

#include "shared/entity.h"
#include "shared/town_object.h"
void ease_reaction_position_to_target(TownObjectRecord *object, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);
void copy_view_position_with_height(TownObjectRecord *unused_object, ObjectPosition *position_out);

void save_person_target_as_spawn_position(struct TownObjectRecord *object, struct ObjectPosition *position,
                                          struct SpriteFrameState *sprite);

extern s16 selected_face_facing_angles[];
extern const s32 owner_sprite_offset_x_scale;
extern s32 owner_sprite_offset_z_scale;

#endif
