#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/window.h"
#include "town/event.h"
#include "town/person.h"
#include "town/event/object.h"

/* Randomize color during an update, then reset it when the timer expires or state changes. */
void randomize_person_color(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *position,
                            SpriteFrameState *sprite) {
    TownStateHandler previous_state;

    sprite->color.c.r = scale_random_by_limit(0x100);
    sprite->color.c.g = scale_random_by_limit(0x100);
    sprite->color.c.b = scale_random_by_limit(0x100);
    previous_state = object->state_callback;
    update_actor_surface_motion(object, collider, position, sprite);
    object->timer--;
    if ((object->timer < 0) || (object->state_callback != previous_state)) {
        set_actor_motion_and_height_sprite(object, &collider->head, position, sprite);
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
}
