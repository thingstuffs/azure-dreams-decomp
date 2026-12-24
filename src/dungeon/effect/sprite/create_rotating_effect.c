#include "dungeon/effect/sprite.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"

/* Increment the dungeon count and initialize a new object's callback and rotation. */
void create_rotating_effect(void)
{
    ObjectNodeHeader *object;
    RotatingEffectBody *effect;

    g_dungeon_status.activity_counts.parts.pending_action_count++;
    object = allocate_list_node(NODE_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = update_effect_controller;
        effect = NODE_BODY(object);
        effect->center.x = view_reference_entity.x.w.i;
        effect->center.y = view_reference_entity.y.w.i;
        effect->center.z = view_reference_entity.z.w.i - 0x30;
    }
}
