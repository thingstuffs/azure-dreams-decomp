#include "common.h"
#include "slus.h"
#include "town/menu/object_setup.h"
#include "town/event/object_setup.h"
#include "shared/sprite_source.h"
#include "town/event/state.h"
#include "town/data.h"
#include "town/menu/animation.h"

/* Select the first emote sprite and set up the standard event update with a no-op state callback. */
void init_emote_animation(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &emote_sprite_entries, 0);
    init_optional_object_state(object, position, sprite, NULL);
}
