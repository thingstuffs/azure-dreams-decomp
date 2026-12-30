#include "common.h"

#include "town/event/bookshelf/bouncing_emote_sprites.h"
#include "town/menu/object.h"
#include "town/data.h"

/* Creates a preset emote sprite 36 units above the given position and returns it, or 0. */
ObjectNodeHeader *create_preset_sprite_object(ObjectPosition *position) {
    return create_emote_sprite_object(position, initialize_emote_sprite_and_scene, emote_sprite_entries);
}
