#include "common.h"

#include "town/menu/object/create_positioned_sprite_object_g01142.h"
#include "town/menu/object.h"
#include "town/data.h"

/* Creates an object at the given position with preset state and sprite data. */
ObjectNodeHeader *create_preset_sprite_object(ObjectPosition *position) {
    return create_emote_sprite_object(position, initialize_emote_sprite_and_scene, emote_sprite_entries);
}
