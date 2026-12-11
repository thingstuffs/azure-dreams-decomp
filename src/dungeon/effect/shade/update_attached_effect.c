#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/shade.h"
#include "engine/entity.h"
#include "dungeon/effect/shade_callbacks_api.h"


/* Updates an attached effect's position, color, growth, and removal flags. */
void update_attached_effect(AttachedEffectBody *effect, ObjectPosition *position, SpriteFrameState *appearance) {
    u16 next_scale;
    void *source;
    ObjectNodeHeader *source_header;
    ObjectPosition *source_position;

    source = effect->target;
    source_position = NODE_HEADER(source)->position;
    source_header = NODE_HEADER(source);
    position->x.w.i = source_position->x.w.i;
    position->y.w.i = source_position->y.w.i;
    position->z.w.i = source_position->z.w.i - 0x32;
    appearance->color.c.b = 0x28;
    appearance->color.c.g = 0x28;
    appearance->color.c.r = 0x28;
    appearance->angle_z = appearance->angle_z + 0x190;
    if (effect->channel_flags & 1) {
        appearance->color.c.r = 0x64;
    }
    if (effect->channel_flags & 2) {
        appearance->color.c.g = 0x64;
    }
    if (effect->channel_flags & 4) {
        appearance->color.c.b = 0x64;
    }
    if (appearance->scale_x < 0x1800U) {
        next_scale = appearance->scale_y + 0x190;
        appearance->scale_y = next_scale;
        appearance->scale_x = next_scale;
    }
    if ((get_entity_effect_value(source, STATUS_DAMAGE_GUARD) << 0x10) == 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    if (source_header->flags & 0x8000) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
