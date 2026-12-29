#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "town/minigame/brief_random_particle_body.h"

/* Advance the position and flag the record and global state when its timer expires. */
void advance_particle_until_timeout(BriefRandomParticleBody *particle, ObjectPosition *motion,
                                    struct SpriteFrameState *unused_sprite) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    particle->ticks_left--;
    if (particle->ticks_left <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}
