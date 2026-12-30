#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor/status.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/item/message.h"
#include "dungeon/effect/sprite/shaded_effect_update_flag.h"
#include "engine/node.h"
#include "slus.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "shared/dir_step.h"
/* Five-state handler: spawn a directional effect object, follow it, then print the result message and finish. */
#include "dungeon/item/effect.h"
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_source.h"

#include "shared/object_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/spell/dark_wave/projectile_trail_and_bursts.h"

enum ResolvedEffectPhase {
    RESOLVED_EFFECT_INIT = 0,
    RESOLVED_EFFECT_FOLLOW_OWNER = 1,
    RESOLVED_EFFECT_SPAWN_COPY = 2,
    RESOLVED_EFFECT_FOLLOW_COPY = 3,
    RESOLVED_EFFECT_WAIT_SPRITES = 4,
};

/* ResolvedItemEffect.follow_spawned controls whether the spell copies the projectile position. */
enum DarkWaveFollow {
    DARK_WAVE_DETACHED = 0, /* Stop copying the position when the spawned node is removed */
    DARK_WAVE_TRACK_COPY = 0x63, /* Copy the live projectile coordinates into the spell each update */
};

/* Runs the Dark Wave spell: shoots a copy of the user's sprite, gives the target damage guard as the shot starts and
 * shows a message when it ends. */
void update_dark_wave_spell(ResolvedItemEffect *effect_state, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner = effect_state->spell.caster;
    EffectDirectionOffsets directions = resolved_item_direction_table;
    ObjectNodeHeader *owner_header = NODE_HEADER(owner);
    ObjectPosition *owner_position = owner_header->position;
    SpriteFrameState *owner_sprite = owner_header->sprite;
    ObjectNodeHeader *node;
    ResolvedItemProjectile *projectile;
    SpriteFrameState *node_sprite;
    ObjectPosition *node_position;
    SpriteFrameState *tile_sprite;
    s8 *message;
    s8 *cursor;

    switch (effect_state->spell.phase) {
    case RESOLVED_EFFECT_INIT:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        shaded_effect_update_flag = SHADED_PARTS_UPDATED;
        effect_state->direction = FACING_DIRECTION(owner->creature.facing);
        effect_state->spell.phase++;
        /* fallthrough */
    case RESOLVED_EFFECT_FOLLOW_OWNER:
        position->x.w.i = owner_position->x.w.i;
        position->y.w.i = owner_position->y.w.i;
        position->z.w.i = owner_position->z.w.i;
        if (*effect_state->spell.context & ACTION_SPELL_RELEASED) {
            effect_state->frame = 0;
            effect_state->spell.phase++;
        }
        break;
    case RESOLVED_EFFECT_SPAWN_COPY:
        node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        if (node != NULL) {
            projectile = NODE_BODY(node);
            projectile->velocity_x = directions.entries[effect_state->direction].x << 16;
            projectile->velocity_y = directions.entries[effect_state->direction].y << 16;
            projectile->phase = ITEM_PROJECTILE_BEGIN;
            projectile->owner = owner;
            projectile->target = owner->creature.target;
            projectile->controller = effect_state;
            projectile->kind = effect_state->spell.variant;
            projectile->direction = effect_state->direction;
            tile_sprite = NODE_HEADER(owner)->sprite;
            effect_state->tile_x = tile_sprite->tile_x + dir_step_x[effect_state->direction];
            effect_state->tile_y = tile_sprite->tile_y + dir_step_y[effect_state->direction];
            if (owner->creature.target != NULL) {
                projectile->target_x = owner->creature.target_tile_x;
                projectile->target_y = owner->creature.target_tile_y;
                projectile->origin_x = tile_sprite->tile_x;
                projectile->origin_y = tile_sprite->tile_y;
                projectile->has_target = 1;
                projectile->phase_timer = 0;
                set_or_clear_actor_status_slot(owner->creature.target, STATUS_DAMAGE_GUARD,
                                               (effect_state->spell.variant >> 2) + 3 + (generate_random_value() & 3));
            } else {
                projectile->range = 0x20;
                projectile->phase_timer = 0;
                projectile->has_target = 0;
            }
            effect_state->complete = 0;
            node_sprite = node->sprite;
            node_sprite->color.c.r = node_sprite->color.c.g = node_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            node_sprite->scale_x = node_sprite->scale_y = ONE;
            *node_sprite = *owner_sprite;
            node_sprite->tpage_abr = BLEND_ADD;
            node_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            node->update_callback = update_item_projectile_and_bursts;
            register_node(node, project_sprite_chain);
            SELECT_VIEW_FRAMES(node_sprite, directional_projectile_frame_indices, owner->creature.facing);
            node_position = node->position;
            node_position->x.v = position->x.v;
            node_position->y.v = position->y.v;
            node_position->z.v = position->z.v;
            effect_state->spawned = node;
            effect_state->motion = node_position;
            effect_state->follow_spawned = DARK_WAVE_TRACK_COPY;
        }
        effect_state->spell.phase++;
        break;
    case RESOLVED_EFFECT_FOLLOW_COPY:
        if (effect_state->follow_spawned == DARK_WAVE_TRACK_COPY) {
            node = effect_state->spawned;
            node_position = effect_state->motion;
            if (node->flags & NODE_REMOVE) {
                effect_state->follow_spawned = DARK_WAVE_DETACHED;
            } else {
                position->x.v = node_position->x.v;
                position->y.v = node_position->y.v;
                position->z.v = node_position->z.v;
            }
        }
        if (effect_state->complete != 0) {
            effect_state->frame = 0;
            effect_state->spell.phase++;
            if (owner->creature.target != NULL) {
                cursor = get_unused_text_buffer();
                message = cursor;
                cursor = append_entity_display_text(owner->creature.target, cursor);
                cursor = expand_text_control_codes(resolved_item_effect_message, cursor);
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
            }
        }
        break;
    case RESOLVED_EFFECT_WAIT_SPRITES:
        effect_state->frame++;
        if (effect_state->frame > 10) {
            effect_state->frame--;
            if (shaded_effect_update_flag == SHADED_PARTS_IDLE) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(effect_state);
            } else {
                shaded_effect_update_flag = SHADED_PARTS_IDLE;
            }
        }
        break;
    }
}
