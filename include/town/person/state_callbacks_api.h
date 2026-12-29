#ifndef TOWN_PERSON_STATE_CALLBACKS_API_H
#define TOWN_PERSON_STATE_CALLBACKS_API_H

/* Kewne's stepwise turn and the countdown before turning back. */
struct TownObjectRecord;
void turn_kewne_follower_by_steps(struct TownObjectRecord *object);
void update_person_countdown_state(struct TownObjectRecord *object);


#endif
