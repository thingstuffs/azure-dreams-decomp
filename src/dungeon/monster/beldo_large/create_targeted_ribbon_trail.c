#include "shared/object_node.h"
#include "dungeon/spell/deaheal/ring_sprites_and_fire_healing.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "slus.h"

#include "dungeon/effect/sprite/ribbon_entries.h"
#include "shared/direction.h"

#define RIBBON_ROWS 8

/* Seed eight rows of a targeted ribbon. The mode selects red, green or blue and combines with the actor's facing to
 * set launch velocity. */
void create_targeted_ribbon_trail(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                  ObjectPosition *target_position, s32 input_color_mode) {
    s16 color_mode = input_color_mode;
    ActorRecord *held_source = actor;
    s16 launch_vectors[DIRECTION_COUNT][3][3] = {
        { { -2, 2, -1 }, { -1, 0, -2 }, { -2, -2, -1 } },
        { { -2, 0, -1 }, { -1, -1, -2 }, { 0, -2, -1 } },
        { { -2, -2, -1 }, { 0, -1, -2 }, { 2, -2, -1 } },
        { { 0, -2, -1 }, { 1, -1, -2 }, { 2, 0, -1 } },
        { { 2, -2, -1 }, { 1, 0, -2 }, { 2, 2, -1 } },
        { { 2, 0, -1 }, { 1, 1, -2 }, { 0, 2, -1 } },
        { { 2, 2, -1 }, { 0, 1, -2 }, { -2, 2, -1 } },
        { { 0, 2, -1 }, { -1, 1, -2 }, { -2, 0, -1 } }
    };
    ObjectNodeHeader *object;
    TargetedRibbonBody *payload;
    SpriteFrameState *render;
    ObjectPosition *effect_position;
    s32 mode;
    s32 left_x;
    u32 blend_and_shade;
    s32 pair_index;
    s32 vertex_index;
    s32 axis;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        payload = NODE_BODY(object);
        payload->ticks_left = 80;
        payload->unk_1A = 80;
        payload->ribbon_index = color_mode;
        payload->target = target_position;
        object->update_callback = update_targeted_ribbon_trail;
        register_node(object, project_sprite_chain);

        render = object->sprite;
        blend_and_shade = 0x60;
        render->tpage_abr = blend_and_shade;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;

        effect_position = object->position;
        effect_position->x.v = origin->x.v;
        effect_position->y.v = origin->y.v;
        effect_position->z.v = origin->z.v;

        left_x = -1;
        payload->vertices[0][0] = left_x;
        payload->vertices[1][0] = 1;
        payload->vertices[3][0] = 1;
        payload->vertices[2][0] = left_x;
        payload->vertices[0][2] = -0x14;
        payload->vertices[1][2] = -0x14;
        payload->vertices[2][2] = -0x14;
        payload->vertices[3][2] = -0x14;

        render = object->sprite;
        render->scale_x = render->scale_y = ONE;
        render->color.c.r = render->color.c.g = render->color.c.b = blend_and_shade;

        mode = color_mode;
        if (mode == TARGET_RIBBON_RED) {
            render->color.c.r = 0xC0;
        }
        if (mode == TARGET_RIBBON_GREEN) {
            render->color.c.g = 0xC0;
        }
        if (mode == TARGET_RIBBON_BLUE) {
            render->color.c.b = 0xC0;
        }

        payload->velocity_x =
            launch_vectors[FACING_DIRECTION(held_source->creature.facing)][mode][0] * 0x50000;
        payload->velocity_y =
            launch_vectors[FACING_DIRECTION(held_source->creature.facing)][mode][1] * 0x50000;
        payload->velocity_z =
            launch_vectors[FACING_DIRECTION(held_source->creature.facing)][mode][2] << 19;
        select_record_entry_and_value(render, ribbon_sprite_entries, 0);

        for (pair_index = 0; pair_index < RIBBON_ROWS; pair_index++) {
            for (vertex_index = 0; vertex_index < RIBBON_EDGE_VERTICES; vertex_index++) {
                axis = 0;
                do {
                    ribbon_vertices[payload->ribbon_index]
                                   [pair_index][vertex_index][axis] =
                                       payload->vertices[vertex_index][axis];
                    axis++;
                } while (axis < 3);
            }
        }
    }

    (void)unused_sprite;
}
