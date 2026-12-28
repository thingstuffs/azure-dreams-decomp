#include "shared/object_node_flags.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/side_sprite.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "shared/audio_commands.h"


/* Once Ghosh's action script 17 is chosen, raises this sprite fast, plays the coin sound, raises it slowly and
 * removes it. */
void raise_ghosh_side_sprite_in_stages(GhoshSideSpriteBody *entity, ObjectPosition *pos, SpriteFrameState *unused_sprite)
{
    ObjectNodeHeader *context_base = ghosh_actor_node;
    s32 state = entity->stage;
    u16 initial_state;
    ActorRecord *context;

    initial_state = entity->stage;
    context = NODE_BODY(context_base);

    switch (state) {
    case 0:
        if (context->tail.scratch.ghosh.script_index == 0x11) {
            entity->stage = initial_state + 1;
            entity->timer = 0;
            return;
        }
        return;
    case 1:
        pos->z.v += WORLD_UNITS(-8);
        entity->timer++;
        if (entity->timer >= 11) {
            entity->timer = 0;
            entity->stage++;
            play_sound_if_enabled(AUDIO_COINS);
            return;
        }
        return;
    case 2:
        pos->z.v += WORLD_UNITS(-2);
        entity->timer++;
        if (entity->timer >= 20) {
            GhoshSideSpriteBody *active_context = NODE_BODY(ghosh_side_sprite_node);
            NODE_HEADER(active_context)->flags |= NODE_REMOVE;
            ghosh_side_sprite_node = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

        return;
    }
}
