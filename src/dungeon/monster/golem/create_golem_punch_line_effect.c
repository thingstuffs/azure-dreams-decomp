#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "sdk/libc.h"
#include "engine/node.h"

/* Create Golem's punch line with random elevation and azimuth. Start it at Golem's position plus the offset of
 * attachment 3 when available. */
struct ObjectNodeHeader *create_golem_punch_line_effect(ActorRecord *actor, ObjectPosition *origin,
                                                        SpriteFrameState *sprite) {
    SVECTOR delta;
    s32 random_value;
    ObjectNodeHeader *object;
    RandomizedOffsetObjectBody *effect;
    SpriteFrameState *effect_sprite;
    SpriteFrameState *source;
    ObjectPosition *effect_position;

    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &NODE_HEADER(actor)->next);
    if (object != NULL) {
        object->update_callback = &update_golem_punch_line_and_damage;
        register_node(object, project_sprite_chain);
        effect = NODE_BODY(object);

        random_value = rand();
        effect->elevation_angle = random_value % 0x1000;

        random_value = rand();
        effect->azimuth_angle = random_value % 0x1000;

        effect->owner = actor;
        effect->owner_position = origin;
        effect->owner_sprite = sprite;
        effect->source_actor = actor;

        effect_sprite = object->sprite;
        effect_sprite->animation_resource = sprite->animation_resource;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_sprite->tpage_abr |= BLEND_ADD;
        select_sprite_entry(effect_sprite, 0x3F, 0);

        effect_position = object->position;
        *effect_position = *origin;

        delta.vx = delta.vy = delta.vz = 0;
        source = effect->owner_sprite;
        if (get_sprite_attachment_offset(source->source, source, &delta, GOLEM_LINE_ATTACHMENT) != NULL) {
            effect_position->x.w.i += delta.vx;
            effect_position->y.w.i += delta.vy;
            effect_position->z.w.i += delta.vz;
            effect->attach_offset_x = delta.vx;
            effect->attach_offset_y = delta.vy;
            effect->attach_offset_z = delta.vz;
        } else {
            effect->attach_offset_x = 0;
            effect->attach_offset_y = 0;
            effect->attach_offset_z = -64;
        }
        return object;
    }
    return NULL;
}
