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
#include "dungeon/level/tile.h"
#include "shared/monster_ids.h"

/* Initialize an entity sprite, its position, and direction-dependent display flags. */
void init_actor_sprite_and_animation(ObjectNodeHeader *node, ObjectPosition *position, SpriteFrameState *sprite,
                                     s32 init_flags) {
    u8 *frame_table;
    s16 extra_flags;
    s32 mode;
    s32 entity_kind;
    ActorRecord *entity_data;

    entity_data = NODE_BODY(node);
    extra_flags = init_flags & ~MONSTER_SPAWN_SIDE_MASK;
    mode = init_flags & MONSTER_SPAWN_SIDE_MASK;

    if (mode == MONSTER_SPAWN_HELPER) {
        if (extra_flags == 0) {
            sprite->animation_resource = load_and_publish_texture_resource_pair(entity_data->creature.species);
        } else {
            sprite->animation_resource = loaded_entity_sprite_resource;
        }
        spell_effect_selector_cache = SPELL_CACHE_INVALID;
    } else {
        if (entity_data->creature.species != MONSTER_BELDO_LARGE) {
            load_and_upload_sprite_resource(entity_data->creature.species);
        }
        entity_kind = entity_data->creature.species;
        bind_sprite_resource_slot_record(node, entity_kind);
    }

    sprite->room_index =
        find_active_room_at_tile(sprite->tile_x,
                                 sprite->tile_y);
    set_record_integer_tile_center(position,
                                   sprite->tile_x,
                                   sprite->tile_y);

    entity_data->creature.ground_height =
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                      position->z.w.i - HEIGHT_STEP);

    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL);
    sprite->flags |= SPRITE_OFFSCREEN;

    frame_table = sprite->frameTable;

    select_sprite_entry(sprite,
                        frame_table[VIEW_DIRECTION(entity_data->creature.facing)],
                        0);

    insert_node_before_primary_actor(node);
    if ((entity_data->creature.property_flags & ACTOR_PARTY_MEMBER) == 0) {
        copy_species_name_to_actor(entity_data);
    }

    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                     (entity_data->creature.state_flags & ACTOR_PLAYER_SIDE)
                                         ? TILE_PLAYER_SIDE_COUNT_MASK
                                         : TILE_OTHER_SIDE_COUNT_MASK);

    entity_data->creature.movement_queue_state = 0;
    entity_data->creature.state_flags |= ACTOR_REFRESH_GROUND;
    create_tracked_effect(node, TRACKED_SHADOW_STANDARD, &sprite->frameTable, &entity_data->creature.facing);

    if (dir_sprite_flag[VIEW_DIRECTION(entity_data->creature.facing)] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
        return;
    }
    sprite->flags &= ~SPRITE_FLIP_X;
}
