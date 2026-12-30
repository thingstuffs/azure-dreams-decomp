/* callback object reset. */
#include "town/person/selfi/magic_burst_and_brightening.h"
#include "town/person.h"
#include "town/person/object.h"

/* Starts a particle burst at the position, then resets and brightens the object. */
void create_object_and_brighten(TownObjectRecord *object, struct ObjectPosition *position, SpriteFrameState *sprite) {
    create_burst_particle_spawner(position);
    reset_object_entry_and_brighten(object, position, sprite);
}

/* Clear the motion ID, set the sprite to gray at its previous red level plus 32 capped at 255, then restore its
 * animation and script handler. */
void reset_object_entry_and_brighten(TownObjectRecord *object, struct ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    u32 intensity;

    set_direction_animations(object, sprite, brighten_object_heading_entries);
    object_index_slots[object->slot].motion_id = 0;

    intensity = sprite->color.c.r;
    intensity += 0x20;
    if (intensity >= 0x100) {
        intensity = COLOR_CHANNEL_MAX;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    reset_person_animation_and_script_handler(object, position, sprite);
}
