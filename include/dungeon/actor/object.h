#ifndef DUNGEON_ACTOR_OBJECT_H
#define DUNGEON_ACTOR_OBJECT_H
#include "shared/sprite_part_command.h"
struct SpriteFrameState;

/* Prototypes of the functions defined in src/dungeon/actor/object/. */
#include "common.h"
struct ActorRecord;
s32 count_familiars_for_strength_talent(struct ActorRecord *entity);

struct ActorRecord;
s32 is_actor_equipment_rustproof(struct ActorRecord *actor);
s16 find_replaced_familiar_slot(struct ActorRecord *target_actor);
struct ActorRecord *choose_fusion_form_and_element(struct ActorRecord *first, struct ActorRecord *second,
                                                   s16 *out_mask);

#include "shared/entity.h"
#include "dungeon/actor/lifecycle.h"

#include "shared/town_object.h"
void install_object_handler_after_countdown(TownObjectRecord *object, ObjectPosition *position,
                                            struct SpriteFrameState *sprite);
s32 has_blindness_protection(ActorRecord *entity);

void init_object_with_seven_tick_counter(TownObjectRecord *object, ObjectPosition *unused_position,
                                         struct SpriteFrameState *sprite);
void init_object_with_six_tick_counter(struct TownObjectRecord *object, ObjectPosition *unused_position,
                                       struct SpriteFrameState *sprite);

struct ObjectNodeHeader *create_positioned_graphic_object(s16 x, s16 y, s16 z, s16 graphic_index,
                                                          struct ActorRecord *target);

extern SpritePartCommand offset_sprite_object_source;
extern TownAnimationSource short_countdown_heading_entries[];
extern TownAnimationSource long_countdown_heading_entries[];

struct OffsetSpritePulseBody;

struct ObjectNodeHeader *create_offset_sprite_object_with_z(s16 pos_x, s16 pos_y, s16 pos_z, ActorRecord *actor);

struct ObjectPosition;

/* Linked copy of install_object_handler_after_countdown. */
void reset_linked_object_animations_after_countdown(struct TownObjectRecord *, struct ObjectPosition *,
                                                    struct SpriteFrameState *);

/* Linked copies of install_object_handler_after_countdown. */
void reset_fur_sweeping_animations_after_countdown(struct TownObjectRecord *, struct ObjectPosition *,
                                                   struct SpriteFrameState *);
void reset_mia_tables_after_countdown(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void apply_actor_status_effect(ActorRecord *actor, s16 status_type);

struct TownPlayerRecord;
void begin_town_fall_while_carrying(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite);
void begin_town_player_throw(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite);
void init_interaction_fallback_action(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                      struct SpriteFrameState *sprite);
#endif
