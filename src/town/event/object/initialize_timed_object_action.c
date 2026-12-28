#include "common.h"
#include "town/event/object_setup.h"
#include "town/event/object.h"
#include "shared/sprite_frame_state.h"
#include "town/event.h"


/* Sets up the object's actor action with the timed action sprite and makes the sprite semi-transparent. */
void init_semitransparent_actor_action(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_actor_action_with_defaults(object, position, sprite, &timed_object_action_sprite_source[0]);
    sprite->tpage_abr = 0;
    sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
}
