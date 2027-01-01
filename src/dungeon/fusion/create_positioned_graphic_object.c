#include "common.h"
#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/positioned_graphic_effect.h"
#include "dungeon/globals.h"

/* Create an additive sprite that waits 28 frames before fading to neutral and disappearing. */
struct ObjectNodeHeader *create_positioned_graphic_object(s16 x, s16 y, s16 z, s16 graphic_index, ActorRecord *target) {
    SpriteFrameState *graphics;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    PositionedGraphicEffectBody *fade;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = fade_color_toward_half_and_complete;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        graphics = object->sprite;
        graphics->source = &linked_graphic_sprite_entries[graphic_index];
        graphics->scale_x = graphics->scale_y = ONE;
        graphics->tpage_abr = BLEND_ADD;
        graphics->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade = NODE_BODY(object);
        fade->target = target;
        fade->frames_left = 28;
    }
    return object;
}
