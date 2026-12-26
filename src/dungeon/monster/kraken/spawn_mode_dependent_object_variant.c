#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/kraken/spawn_mode_dependent_object_variant.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/monster/kraken/spawn_configured_overlay_effect.h"
#include "modules/dungeon_ovl_edb06c.h"

/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of spawn_flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Kraken with frames at kraken_slot_c_direction_frames and a gray child display using frame 39 and an adjusted
 * palette. */
ActorRecord *spawn_kraken_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work;
    s8 saved_tile_x;
    s8 saved_tile_y;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 left;
    s32 right;
    ObjectNodeHeader *child_obj;
    SpriteFrameState *elem;
    s32 count;
    s32 i;

    struct SpriteBundle **child_arg;
    u16 flags;
    u16 child_flags;
    u16 elem_flags;

    work = 0;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, (saved_tile_x = tile_x, &scene_object_list_anchor.next));
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = func_8016AB64;
        work->species = MONSTER_KRAKEN;
        register_node(obj, project_sprite_chain);
        actor = work;

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->frameTable = kraken_slot_f_direction_frames;
        part_b->tile_x = saved_tile_x;
        part_b->tile_y = saved_tile_y;

        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((spawn_flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        right = generate_random_value();
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP, (right & 0x3F) | 0x20);
                        part_b->frameTable = kraken_slot_f_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = func_8016B1A4;
        work->flags1C |= ACTOR_HOVERING;
        actor->height_offset.parts.high = -16;
        flags = actor->action_state_flags;
        actor->tail.scratch.kraken.unk_A8 = 0;
        actor->action_count = 1;
        actor->action_state_flags = flags | 0x4000; /* set and cleared, nothing reads it */

        count = 0;
        do {
            child_obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            actor->action_data.child_nodes[count] = child_obj;
            if (child_obj != 0) {
                BlockSpriteBody *child;

                child = NODE_BODY(child_obj);

                child->entry_count = 1;
                i = 0;

                while (i < child->entry_count) {
                    elem = &child->entries[i];
                    child_flags = child->flags;
                    child->flags = child_flags | BLOCK_SPRITES_HIDDEN;
                    child_arg = part_b->animation_resource;
                    elem_flags = elem->flags;
                    elem->tpage_abr = BLEND_ADD_QUARTER;
                    elem->animation_resource = child_arg;
                    elem->flags = elem_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

                    elem->clut = part_b->clut - CLUT_ROWS(2);
                    elem->color.word = 0x00C0C0C0;
                    actor->action_data.child_nodes[count]->update_callback = advance_block_sprite_entries;

                    select_sprite_entry(elem, 39, 0);

                    i++;
                    child->source_id = 0;
                    set_animation_child_source(part_b, draw_sprite_effect_quads, 0);
                    child->owner_flags = &obj->flags;
                }
            }
            count++;
        } while (count < actor->action_count);
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
