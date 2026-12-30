#ifndef TOWN_PERSON_SLOT_CALLBACKS_H
#define TOWN_PERSON_SLOT_CALLBACKS_H

#include "common.h"
#include "shared/town_object.h"

/* Person initializers register fixed slots. The transform initializer takes its slot from the variant. */
void init_cherrl_in_bed_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);
void init_pen_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_barry_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_wotta_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_silver_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_jorda_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_hush_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_nadia_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_nicos_dad_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_etto_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_shin_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_narrator_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite);
void init_dar_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_weedy_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_little_brother_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);
void init_customer_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite);
void init_orchid_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_sung_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_ming_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_dancer_70_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_dancer_71_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_dancer_72_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_dancer_73_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_horse_75_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_horse_76_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_horse_77_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_horse_78_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_butler_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);
void init_fur_person(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
void init_fur_with_follower_sprite(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
void init_bet_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_granny_person(TownObjectRecord *actor, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);
void init_dr_hal_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_patty_person(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
void init_kikka_person(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_bunny_person(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_mother_in_bed_person(TownObjectRecord *body, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);
void init_barten_person(TownObjectRecord *body, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);
void init_nada_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_dai_person(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_romi_person(TownObjectRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_aunt_74_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_okami_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_tonka_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_issac_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_naco_person(TownObjectRecord *object, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite);
void init_master_person(TownObjectRecord *object, ObjectPosition *unused_position,
                        struct SpriteFrameState *unused_sprite);
void init_aunt_person(TownObjectRecord *object, ObjectPosition *unused_position,
                      struct SpriteFrameState *unused_sprite);
void init_uncle_person(TownObjectRecord *object, ObjectPosition *unused_position,
                       struct SpriteFrameState *unused_sprite);
void init_grandpa_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                              struct SpriteFrameState *sprite);
void init_grandpa_person(TownObjectRecord *object, ObjectPosition *unused_position,
                         struct SpriteFrameState *unused_sprite);
void init_granny_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite);
void init_hunter_52_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                struct SpriteFrameState *sprite);
void init_hunter_53_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_hunter_55_person(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_big_brother_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                  struct SpriteFrameState *sprite);
void init_big_brother_person(TownObjectRecord *object, ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);
void init_little_brother_pool_person(TownObjectRecord *object, ObjectPosition *unused_position,
                                     struct SpriteFrameState *sprite);
void init_see_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_hear_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_pop_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_pop_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_man_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void init_shiela_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_girl1_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_girl2_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_transform_object(TownObjectRecord *object, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite);
void init_patty_carrying_person(TownObjectRecord *body, ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);

#endif
