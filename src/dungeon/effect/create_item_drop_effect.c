#include "dungeon/actor/effect.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect.h"
#include "engine/node.h"
#include "dungeon/system.h"

#include "dungeon/effect/tracked_sprite.h"
#include "engine/menu.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"

/* Launch the item drop sprite upward. If allocation fails, try to place the item on the floor. */
ObjectNodeHeader *create_item_drop_effect(u32 x, u32 y, s32 z, DungeonItemEntry *item) {
    SpriteFrameState *appearance;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    ItemDropEffectBody *drop;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != NULL) {
        register_node(effect, project_sprite_chain);
        effect->update_callback = animate_item_drop_effect;
        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        position->velocity_z.w.i = -0x12;
        appearance = effect->sprite;
        appearance->color.word = COLOR_NEUTRAL;
        appearance->scale_x = appearance->scale_y = 0xC90;
        appearance->source = get_item_sprite_source(item);
        drop = NODE_BODY(effect);
        drop->grid_x = x >> TILE_SHIFT;
        drop->grid_y = y >> TILE_SHIFT;
        drop->item = *item;
        create_tracked_effect(effect, TRACKED_SHADOW_STANDARD, NULL, NULL);
        play_sound_if_enabled(AUDIO_ITEM_DROP);
    } else {
        place_item_at_valid_floor_position((x << 10) >> 16,
                                           (y << 10) >> 16,
                                           z,
                                           item_effect_descriptor, item);
    }
    return effect;
}
