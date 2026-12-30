/* timed actor motion. */
#include "town/person/timed_actor_motion_g00677.h"
#include "town/person.h"
#include "shared/direction.h"

/* On expiry, start the turn animation, face three quarters of a turn and schedule movement for three times the
 * variant in ticks. */
void turn_object_after_timeout(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        set_direction_animations((object), sprite, mia_stalker_turn_heading_entries);
        object->state_callback = decrement_entity_timer_updating_motion;
        object->heading = 3 * ANGLE_QUARTER_TURN;
        object->timer = object->variant * 3;
    }
}

/* Decrement the timer and move toward smaller Y facing half a turn. When it goes negative, face three quarters of a
 * turn and start a three-tick slide. */
void decrement_entity_timer_updating_motion(TownObjectRecord *entity, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    s16 ticks_left;

    ticks_left = --entity->timer;
    if (ticks_left < 0) {
        set_direction_animations(entity, sprite, mia_stalker_turn_heading_entries);
        entity->timer = 3;
        entity->state_callback = &slide_until_countdown_expires;
        entity->heading = 3 * ANGLE_QUARTER_TURN;
        return;
    }
    entity->heading = ANGLE_HALF_TURN;
    position->y.v += -0x155555;
}
