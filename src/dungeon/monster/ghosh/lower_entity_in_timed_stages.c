#include "shared/object_node_flags.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/side_sprite.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"


/* Lowers the entity in two timed stages, then flags completion and clears the active pointer. */
void lower_entity_in_timed_stages(GhoshSideSpriteBody *entity, ObjectPosition *pos)
{
    void *node_data = ghosh_actor_node;
    u8 *context_base = node_data;
    s32 state = entity->stage;
    s32 expected_state;
    u16 initial_state;
    u8 *context;

    initial_state = entity->stage;
    context = NODE_BODY(context_base);

    switch (state) {
    case 0:
        if (*(s16 *)(context + 0xAC) == 0x11) {
            entity->stage = initial_state + 1;
            entity->timer = 0;
            return;
        }
        return;
    case 1:
        pos->z.v += 0xFFF80000;
        entity->timer++;
        if ((s16)entity->timer >= 11) {
            entity->timer = 0;
            entity->stage++;
            play_sound_if_enabled(0x516);
            return;
        }
        return;
    case 2:
        pos->z.v += 0xFFFE0000;
        entity->timer++;
        if ((s16)entity->timer >= 20) {
            void *node_data = ghosh_side_sprite_node;
            u8 *active_context = node_data;
            active_context += 0x20;
            NODE_HEADER(active_context)->flags |= NODE_REMOVE;
            ghosh_side_sprite_node = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

        return;
    }
}
