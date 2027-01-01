#include "common.h"
#include "shared/sprite_source.h"
#include "slus.h"
#include "town/data.h"
#include "town/event/bookshelf/bouncing_emote_sprites.h"
#include "town/event/object_setup.h"
#include "town/event/state.h"
#include "town/menu/animation.h"
#include "town/menu/effect.h"
#include "town/menu/object.h"
#include "town/menu/object_setup.h"
#include "town/scene/list_setup.h"

/* Creates emote sprite objects and sets up their animation.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Select the first emote sprite, add its collider to the scene using flat_object_bounds and install the common
 * state handlers. */
void init_emote_sprite_and_scene(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &emote_sprite_entries, 0);
    init_scene_list_node(&object->collider.head, position, &flat_object_bounds);
    init_optional_object_state(object, position, sprite, common_object_state_handlers);
}

/* Select the first emote sprite and set up the standard event update with a no-op state callback. */
void init_emote_animation(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &emote_sprite_entries, 0);
    init_optional_object_state(object, position, sprite, NULL);
}

/* Creates a preset emote sprite 36 units above the given position and returns it, or 0. */
ObjectNodeHeader *create_preset_sprite_object(ObjectPosition *position) {
    return create_emote_sprite_object(position, init_emote_sprite_and_scene, emote_sprite_entries);
}
