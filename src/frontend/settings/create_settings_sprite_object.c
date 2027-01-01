#include "common.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "frontend/settings.h"
#include "frontend/settings/initialization.h"
#include "frontend/settings/owner_linked_body.h"

/* Creates a settings screen sprite at the given x and y with the given update routine, sprite source and owner;
 * returns its node, or 0. */
ObjectNodeHeader *create_settings_sprite_object(
    SettingsPositionPair *position,
    void (*update_callback)(struct SettingsOwnerLinkedBody *, struct ObjectPosition *, struct SpriteFrameState *),
    SpritePartCommand *sprite_source, SettingsScreenBody *owner) {
    ObjectNodeHeader *object;
    SpriteFrameState *render_state;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        SettingsOwnerLinkedBody *body = NODE_BODY(object);

        object->update_callback = update_callback;
        object->position->x.v = position->x.v;
        object->position->y.v = position->y.v;
        register_node(object, draw_linked_sprites);
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->source = sprite_source;
        render_state->color.word = COLOR_NEUTRAL;
        body->owner = owner;
    }
    return object;
}
