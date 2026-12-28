#include "shared/sprite_frame_state.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/fade_message.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"








/* Create the object run by fade_scene_for_message, black and with no size at first, and count it as a pending
 * action. */
void create_fade_message_effect(void) {
    ObjectNodeHeader * object;
    ObjectPosition *position;
    SpriteFrameState *primitive;
    GhoshFadeMessageBody *body;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != 0) {
        object->update_callback = fade_scene_for_message;
        register_node(object, draw_linked_sprites);

        position = object->position;
        position->x.w.i = position->y.w.i = position->z.w.i = 0;

        primitive = object->sprite;
        primitive->scale_y = 0;
        primitive->scale_x = 0;
        primitive->color.c.b = 0;
        primitive->color.c.g = 0;
        primitive->color.c.r = 0;

        body = NODE_BODY(object);
        body->sprite_data = ghosh_sprite_payload_template;
        primitive->source = &body->sprite_data;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
