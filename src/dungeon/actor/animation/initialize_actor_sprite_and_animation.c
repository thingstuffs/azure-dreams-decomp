#include "slus.h"
#include "engine/texture.h"
#include "dungeon/actor/entity_resource_read_complete.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/level.h"
#include "engine/graphics.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"


/* Initialize an entity sprite, its position, and direction-dependent display flags. */
void initialize_actor_sprite_and_animation(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite, s32 init_flags)
{
    u8 *frame_table;
    s32 extra_flags;
    s32 mode;
    s32 entity_kind;
    ActorRecord *entity_data;

    entity_data = NODE_BODY(node);
    extra_flags = init_flags & ~3;
    mode = init_flags & 3;

    if (mode == 2) {
        if ((extra_flags << 16) == 0) {
            /* animation_resource stays an int until its pointee is decided. */
            sprite->animation_resource =
                (s32)(unsigned long)load_and_publish_texture_resource_pair(entity_data->species);
        } else {
            /* animation_resource stays an int until its pointee is decided. */
            sprite->animation_resource = (s32)(unsigned long)loaded_entity_sprite_resource;
        }
        spell_effect_selector_cache = -1;
    } else {
        if (entity_data->species != 0x38) {
            load_and_upload_sprite_resource(entity_data->species);
        }
        entity_kind = entity_data->species;
        bind_sprite_resource_slot_record((struct Source_827C *)node, entity_kind);
    }

    sprite->room_index =
        find_active_rect_containing_point(sprite->tile_x,
                      sprite->tile_y);
    set_record_integer_tile_center(position,
                  sprite->tile_x,
                  sprite->tile_y);

    entity_data->ground_height =
        sample_terrain_surface_height((u16)position->x.w.i,
                      (u16)position->y.w.i,
                      (u16)position->z.w.i - 0x20);

    sprite->scale_y = 0x1000;
    sprite->scale_x = 0x1000;
    sprite->color.word = 0x2C808080;
    sprite->flags |= SPRITE_OFFSCREEN;

    frame_table = sprite->frameTable;

    select_sprite_entry(sprite,
                  frame_table[VIEW_DIRECTION(entity_data->facing)],
                  0);

    insert_node_before_primary_actor(node);
    if ((entity_data->flags14 & ACTOR_PARTY_MEMBER) == 0) {
        copy_species_name_to_actor(entity_data);
    }

    cycle_map_cell_flags(sprite->tile_x,
                  sprite->tile_y,
                  (entity_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

    entity_data->movement_queue_state = 0;
    entity_data->flags1C |= ACTOR_REFRESH_GROUND;
    create_tracked_effect(node, 0, &sprite->frameTable, &entity_data->facing);

    if (dir_sprite_flag[
            VIEW_DIRECTION(entity_data->facing)] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
        return;
    }
    sprite->flags &= ~SPRITE_FLIP_X;
}
