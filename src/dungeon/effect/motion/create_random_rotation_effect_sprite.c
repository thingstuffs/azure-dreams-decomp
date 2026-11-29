#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "slus.h"

typedef struct S_80024130_0 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    void * unk_10;
    u8 pad_14[0x18];
    struct OrbitBurstSpell *owner;
} S_80024130_0;

   /* arg1 in create_random_rotation_effect_sprite */

extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */
extern SpriteSourceEntry D_800DE8E8[];

/* Creates an object with the given owner, position, and a randomized rotation. */
void *create_random_rotation_effect_sprite(struct OrbitBurstSpell *owner, SpellMotion *position)
{
    s32 random_value;
    s32 rounded_value;
    SpriteFrameState *visual;
    S_80024130_0 *object;
    ObjectPosition *object_pos;
    u16 pos_z;
    void *result;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object->unk_10 = advance_random_rotation_flight_sprite;
        visual = object->unk_0C;
        object->owner = owner;
        visual->color.c.b = 0x80;
        visual->color.c.g = 0x80;
        visual->color.c.r = 0x80;
        select_record_entry_and_value(visual, D_800DE8E8, 0);
        visual->scale_y = 0x1000;
        visual->scale_x = 0x1000;
        rounded_value = rand();
        random_value = rounded_value;
        if (random_value < 0) {
            rounded_value = random_value + 0xFFF;
        }
        visual->angle_z = (random_value % 4096);
        register_node(object, project_sprite_chain);
        object_pos = object->unk_08;
        object_pos->x.w.i = position->x.w.i;
        object_pos->y.w.i = position->y.w.i;
        pos_z = position->z.w.i;
        result = object;
        object_pos->z.w.i = pos_z;
        return result;
    } else {
        result = 0;
        return result;
    }
}
