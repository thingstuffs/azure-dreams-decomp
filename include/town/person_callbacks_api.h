#ifndef TOWN_PERSON_CALLBACKS_API_H
#define TOWN_PERSON_CALLBACKS_API_H

/* Person script motion and the reaction callbacks for Selfi and Nico. */
struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;
void finish_selfi_magic_fade(struct TownObjectRecord *object, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite);
void run_person_script_motion(struct TownObjectRecord *object, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite, int unused_arg);
void spin_actor_then_start_nico_reaction(struct TownObjectRecord *object, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

#endif
