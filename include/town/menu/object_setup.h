#ifndef TOWN_MENU_OBJECT_SETUP_H
#define TOWN_MENU_OBJECT_SETUP_H
#include "shared/town_object.h"

/* Initialize scene objects with resource data and sprite callbacks. */
struct SpriteFrameState;
typedef void (*EmoteObjectCallback)(TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);

void initialize_animated_town_sprite(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_washed_dish_effect(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

void initialize_item_effect_sprite(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

void initialize_emote_animation(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *animation_state);

struct ObjectPosition;
struct TownObjectRecord;

/* Linked copy of initialize_emote_sprite_and_scene. */
void initialize_emote_sprite_and_scene(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

#endif
