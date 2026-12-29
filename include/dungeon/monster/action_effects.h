#ifndef DUNGEON_MONSTER_ACTION_EFFECTS_H
#define DUNGEON_MONSTER_ACTION_EFFECTS_H

#include "common.h"
#include "shared/sprite_source.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_volcano_rock_summon(struct ActorRecord *body, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *actor);
void create_tracked_attachment_sprite(struct ActorRecord *body, struct ObjectPosition *base_position,
                                      struct SpriteFrameState *unused_sprite);

/* Entry zero supplies both the growing preview and the tile actor it creates. */
extern SpriteSourceEntry volcano_rock_sprite_sources[];

#endif
