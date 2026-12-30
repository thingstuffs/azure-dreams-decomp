#ifndef DUNGEON_SPELL_FLAME_SWORD_UPDATE_FLAME_SWORD_SPELL_H
#define DUNGEON_SPELL_FLAME_SWORD_UPDATE_FLAME_SWORD_SPELL_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/scene.h"

#include "engine/node/allocation.h"
#include "slus.h"
#include "dungeon/effect/attached_sprite_burst.h"
typedef void (*TintedSpriteActionEntry)(TintedSpriteCopySpell *action, ObjectPosition *saved_position);
void update_flame_sword_spell(TintedSpriteCopySpell *action, ObjectPosition *saved_position);
#endif
