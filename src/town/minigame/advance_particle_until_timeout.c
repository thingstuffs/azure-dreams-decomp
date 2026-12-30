#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "town/minigame/brief_random_particle_body.h"

/* Advance the position and flag the record and global state when its timer expires. */
void update_particle_until_timeout(BriefRandomParticleBody *particle, ObjectPosition *position,
                                    struct SpriteFrameState *unused_sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    particle->ticks_left--;
    if (particle->ticks_left <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}
