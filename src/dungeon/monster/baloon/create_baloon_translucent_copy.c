#include "dungeon/monster/baloon.h"
#include "dungeon/effect/sprite.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "engine/node.h"

/* Copy a directional sprite as a translucent four-frame copy and anchor it above the source. */
void create_baloon_translucent_copy(void *unused, ObjectPosition *source_motion,
    SpriteFrameState *source_sprite, ActorRecord *actor)
{
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    AnchoredDirectionalObjectBody *work;
    ObjectPosition *position;

    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        u8 *frames;

        work = NODE_BODY(object);
        work->remaining = 4;
        work->duration = 4;
        object->update_callback = update_effect_countdown;
        work->source_position = source_motion;
        sprite = object->sprite;
        *sprite = *source_sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut = 0xFF80;
        sprite->depth_bias = -6;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(object, project_sprite_chain);
        frames = baloon_translucent_effect_direction_frames;
        sprite->frameTable = frames;
        select_sprite_entry(sprite,
            frames[VIEW_DIRECTION(actor->facing)], 0);
        position = object->position;
        position->x.w.i = source_motion->x.w.i;
        position->y.w.i = source_motion->y.w.i;
        position->z.w.i = source_motion->z.w.i + source_motion->velocity_z.w.i;
    }
}
