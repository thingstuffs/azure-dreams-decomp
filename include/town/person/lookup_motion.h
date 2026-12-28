#ifndef TOWN_PERSON_LOOKUP_MOTION_H
#define TOWN_PERSON_LOOKUP_MOTION_H

struct TownObjectRecord;
struct ObjectPosition;

void set_object_z_with_sine_offset(struct TownObjectRecord *object, struct ObjectPosition *position);

#endif
