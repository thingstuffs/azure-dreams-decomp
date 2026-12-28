#include "dungeon/effect/sprite.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"

/* Counts a pending action and creates an effect controller centered 48 units above the player. */
void create_rotating_effect(void)
{
    ObjectNodeHeader *object;
    RotatingEffectBody *effect;

    g_dungeon_status.activity_counts.parts.pending_action_count++;
    object = allocate_list_node(NODE_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = update_orbiting_particle_swarm;
        effect = NODE_BODY(object);
        effect->center.x = view_reference_entity.x.w.i;
        effect->center.y = view_reference_entity.y.w.i;
        effect->center.z = view_reference_entity.z.w.i - 0x30;
    }
}
