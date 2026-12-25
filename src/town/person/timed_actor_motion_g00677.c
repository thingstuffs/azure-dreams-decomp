/* timed actor motion. */
#include "town/person/timed_actor_motion_g00677.h"
#include "town/person.h"
#include "shared/direction.h"

/* Decrement the object's countdown and advance its state when the countdown expires. */
void turn_object_after_timeout(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        initialize_object_entries((object), sprite, mia_stalker_turn_heading_entries);
        object->state_callback = decrement_entity_timer_updating_motion;
        object->heading = 3 * ANGLE_QUARTER_TURN;
        object->timer = object->variant * 3;
    }
}

/* Decrement the entity's timer, updating motion until the next state begins. */
void decrement_entity_timer_updating_motion(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 ticks_left;

    ticks_left = --entity->timer;
    if (ticks_left < 0) {
        initialize_object_entries(entity, sprite, mia_stalker_turn_heading_entries);
        entity->timer = 3;
        entity->state_callback = &slide_until_countdown_expires;
        entity->heading = 3 * ANGLE_QUARTER_TURN;
        return;
    }
    entity->heading = ANGLE_HALF_TURN;
    motion->y.v += -0x155555;
}
