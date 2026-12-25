#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/item/message.h"
#include "shared/sound_state.h"
#ifndef DUNGEON_ACTOR_SPELL_RESOURCE_IDS_G01008_H
#define DUNGEON_ACTOR_SPELL_RESOURCE_IDS_G01008_H
#include "engine/node/allocation.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

struct ObjectPosition;
/* spell resource ids g01008. Shared declarations. */

/* Spell resource ids. */
/* Spell resource ids shared declarations. */
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/def_table.h"
#include "shared/sys_flags.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "sdk/rand.h"



#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/actor/spell_effect_cache_data.h"
extern u8 active_spell_parameters[];
extern u8 spell_period[];
extern u8 spell_mp_costs[];
extern u8 alternate_spell_mp_costs[];
extern u8 spell_cast_verb_text[12];
#include "modules/control_cd.h"
#include "slus.h"
extern u8 spell_resource_load_state;
extern s32 spell_audio_cues[];
struct CdReadCommand;
extern struct CdReadCommand spell_effect_module_read_descriptor;

/* Functions defined in this file. */
s16 resolve_spell_effect_resource_id(s16 index);
SpellEffectUpdate load_spell_effect_code(s16 selection_id, s16 alternate_table, s32 unused);

#endif
