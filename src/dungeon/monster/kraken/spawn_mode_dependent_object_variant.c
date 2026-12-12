#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "engine/node/registration.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/kraken/spawn_mode_dependent_object_variant.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/monster/kraken/spawn_configured_overlay_effect.h"

/* Spawn this overlay's 0x112 object: fill its two sub-parts from kind_id/variant/spawn_value, apply the 0x6000 or 0x2000 flag pair the low two bits of spawn_flags select (or the random 0x20-mask variant), and run the two setup calls. */
/* Creates Kraken with frames at kraken_slot_c_direction_frames and a gray child display using frame 39 and an adjusted
 * palette. */
void *spawn_kraken(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c)
{
    s32 kind;
    ActorRecord *work;
    s8 held_a;
    s8 held_b;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s16 held_flags;
    ActorRecord *current;
    ActorRecord *base;
    void *child_obj;
    SpriteFrameState *elem;
    s32 count;
    register s32 i;

    s32 child_arg;
    u16 flags;
    u16 child_flags;
    u16 elem_flags;

    work = 0;
    held_b = attr_b;
    held_flags = spawn_flags;
    obj = allocate_list_node(0x112, (held_a = attr_a, &scene_object_list_anchor.next));
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = func_80158B64;
        work->species = MONSTER_KRAKEN;
        register_node(obj, project_sprite_chain);
        actor = work;

        part_a = obj->position;
        part_a->z.w.i = attr_c;
        part_b = obj->sprite;
        kind = spawn_flags & 3;
        part_b->frameTable = kraken_slot_c_direction_frames;
        part_b->tile_x = held_a;
        part_b->tile_y = held_b;

        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            left = work->flags14 | ACTOR_CLASS_ENABLED;
            right = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = left;
            work->flags1C = right;
        } else {
            if (((spawn_flags & ~3) << 16) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        right = generate_random_value();
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP, (right & 0x3F) | 0x20);
                        part_b->frameTable = kraken_slot_c_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, held_flags);

        actor->action_id = 0xFF;
        actor->route_room = -1;
        actor->unk_8C.handler = func_801591A4;
        work->flags1C |= 0x00040000;
        actor->height_offset.parts.high = -16;
        flags = actor->action_state_flags;
        actor->unk_A8 = 0;
        actor->unk_9E = 1;
        actor->action_state_flags = flags | 0x4000;

        current = actor;
        count = 0;
        do {
            child_obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
            current->unk_A4.address = child_obj;
            if (child_obj != 0) {
                BlockSpriteBody *child;

                child = NODE_BODY(child_obj);

                child->entry_count = 1;
                i = 0;
                base = current;

                while (i < child->entry_count) {
                    elem = &child->entries[i];
                    child_flags = child->flags;
                    child->flags = child_flags | 0x8000;
                    child_arg = part_b->animation_resource;
                    elem_flags = elem->flags;
                    elem->tpage_abr = 96;
                    elem->animation_resource = child_arg;
                    elem->flags = elem_flags | 0xC;

                    elem->clut = ((s16)(part_b->clut)) - 128;
                    elem->color.word = ((u32)(0x00C0C0C0));
                    ((ObjectNodeHeader *)base->unk_A4.address)->update_callback = advance_block_sprite_entries;

                    select_sprite_entry(elem, 39, 0);

                    i++;
                    child->source_id = 0;
                    set_animation_child_source(part_b, draw_sprite_effect_quads, 0);
                    child->owner_flags = &obj->flags;
                }
            }
            current = (ActorRecord *)((u8 *)current + 4);
            count++;
        } while (count < actor->unk_9E);
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
