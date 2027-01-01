#include "shared/object_node.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"
#include "engine/graphics.h"
#include "engine/node.h"

/* Creates a blinking copy of Beldo's sprite with the encounter's frames, offset from the player's position in Y. */
void create_secondary_encounter_object(void) {
    u8 *frames;
    s32 table_index;
    ObjectPosition *position;
    SpriteFrameState *source_data;
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    SecondaryEncounterObjectBody *body;

    source_data = beldo_actor_node->sprite;
    object = alloc_flagged_object_node(NODE_WITH_ANIMATION);
    if (object != NULL) {
        render_data = object->sprite;
        body = NODE_BODY(object);
        body->frame = 0;
        object->update_callback = update_timed_blink_effect;
        *render_data = *source_data;
        render_data->flags =
            (render_data->flags & ~SPRITE_HIDDEN) | SPRITE_DOUBLE_OFFSETS;
        register_node(object, project_sprite_chain);
        frames = encounter_overlay_work + 0x3A80;
        table_index = frames[0];
        render_data->frameTable = frames;
        select_sprite_entry(render_data, table_index, 0);
        render_data->depth_bias = 6;
        render_data->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        position = object->position;
        position->x.w.i = view_reference_entity.x.w.i;
        position->y.w.i = view_reference_entity.y.w.i - 1024;
        position->z.w.i = view_reference_entity.z.w.i;
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        secondary_encounter_object = object;
    }
}
