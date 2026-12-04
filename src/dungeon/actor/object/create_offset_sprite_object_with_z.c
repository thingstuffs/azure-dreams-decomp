#include "engine/node/allocation.h"
#include "shared/entity_height_offsets.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/effect.h"

typedef struct S_80027368_2 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_80027368_2;   /* arg3 in create_offset_sprite_object_with_z */




/* Creates a sprite object at the given position with a source-dependent Z offset. */
void *create_offset_sprite_object_with_z(s16 pos_x, s16 pos_y, s16 pos_z, S_80027368_2 *source)
{
    ObjectNodeHeader *object;
    ObjectPosition *part;
    SpriteFrameState *sprite;
    OffsetSpritePulseBody *work;

    object = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = &D_80027164;
        register_node(object, project_sprite_chain);
        part = object->position;
        part->x.w.i = pos_x;
        part->y.w.i = pos_y;
        part->z.w.i =
            pos_z - (entity_height_offsets[source->unk_13] >> 1);
        sprite = object->sprite;
        sprite->source = &offset_sprite_object_source;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        work = NODE_BODY(object);
        work->source_body = source;
        work->ticks_left = 0x10;
    }
    return object;
}
