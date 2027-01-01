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
void raise_ghosh_side_sprite_in_stages(GhoshSideSpriteBody *entity, ObjectPosition *position,
                                       SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *ghosh_node = ghosh_actor_node;
    s32 state = entity->stage;
    u16 initial_state;
    ActorRecord *ghosh_body;

    initial_state = entity->stage;
    ghosh_body = NODE_BODY(ghosh_node);

    switch (state) {
    case GHOSH_SIDE_WAIT_FOR_SCRIPT:
        if (ghosh_body->tail.scratch.ghosh.script_index == 0x11) {
            entity->stage = initial_state + 1;
            entity->timer = 0;
            return;
        }
        return;
    case GHOSH_SIDE_RISE_FAST:
        position->z.v += WORLD_UNITS(-8);
        entity->timer++;
        if (entity->timer >= 11) {
            entity->timer = 0;
            entity->stage++;
            play_sound_if_enabled(AUDIO_COINS);
            return;
        }
        return;
    case GHOSH_SIDE_RISE_SLOW:
        position->z.v += WORLD_UNITS(-2);
        entity->timer++;
        if (entity->timer >= 20) {
            GhoshSideSpriteBody *side_sprite = NODE_BODY(ghosh_side_sprite_node);
            NODE_HEADER(side_sprite)->flags |= NODE_REMOVE;
            ghosh_side_sprite_node = NULL;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

        return;
    }
}
