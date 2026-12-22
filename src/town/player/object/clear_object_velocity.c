#include "town/player/object/entity_record_fields.h"
#include "shared/entity.h"
#include "town/player/object.h"


/* Clears the record's three fields at offsets 0x0C through 0x14. */
void clear_object_velocity(ObjectPosition *motion) {
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
}
