/* callback object reset. */
#include "town/person/callback_object_reset_g00688.h"
#include "town/person.h"
#include "town/person/object.h"

/* Prepare the context and forward the arguments to the next handler. */
void create_object_and_brighten(TownObjectRecord *object, struct ObjectPosition *position, SpriteFrameState *sprite) {
    create_burst_particle_spawner(position);
    reset_object_entry_and_brighten(object, position, sprite);
}

/* Reset the object's table entry and brighten the packet to a clamped grayscale intensity. */
void reset_object_entry_and_brighten(TownObjectRecord *object, struct ObjectPosition *position, SpriteFrameState *sprite) {
    u32 intensity;

    initialize_object_entries(object, sprite, brighten_object_heading_entries);
    object_index_slots[object->slot].motion_id = 0;

    intensity = sprite->color.c.r;
    intensity += 0x20;
    if (intensity >= 0x100) {
        intensity = 0xFF;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    apply_object_setup_and_update(object, position, sprite);
}
