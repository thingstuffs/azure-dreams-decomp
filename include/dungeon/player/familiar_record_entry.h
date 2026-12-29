#ifndef DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H
#define DUNGEON_PLAYER_FAMILIAR_RECORD_ENTRY_H

#include "game.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_status.h"

struct ActorRecord;
struct ObjectNodeHeader;

/* FamiliarRecord.status holds timed effects in these slots. */
enum ActorStatusSlots {
    ACTOR_LAST_STATUS_SLOT = 3, /* Last of the four status slots */
    ACTOR_STATUS_SLOT_COUNT = 4, /* Allow one status id and timer per slot */
};

/* Recall saves the first 0x8C bytes of an actor, ending before the action
 * handler. Fusion copies into an equally sized preview. The slot table
 * can point at this common prefix of a live actor or at a saved entry.
 * ActorRecord begins with it. */
typedef struct FamiliarRecord {
    /* 0x000 */ unsigned char attack; /* attack stat: level-up grows it from the species growth row, the attack item adds one; apply_entity_effects derives base_attack from it */
    /* 0x001 */ unsigned char defense; /* defense stat: level-up grows it, the defense item adds one; apply_entity_effects derives base_defense from it */
    /* 0x002 */ unsigned char agility; /* agility stat: level gain raises it and level loss lowers it, the speed item adds one up to 0xFF; nothing found that uses it in combat or movement */
    /* 0x003 */ unsigned char luck; /* luck stat: chance rolls take a random value modulo it and skip the roll at zero; level-up grows it, the luck item adds one; the player's swings with a sine each turn (lower while cursed); prepare_directional_attack adds (random % attacker luck) * 4 to the hit baseline, makes the hit critical when a roll of 0..127 is not above luck >> 6 (>> 1 when angry) and rolls for a dodge by the luck of the target only if it has no MP or is blind, paralyzed or asleep */
    /* 0x004 */ unsigned char level_max_mp; /* maximum MP from level growth; apply_entity_effects copies it to max_mp, doubled (capped at 255) under TALENT_MP_INCREASED */
    /* 0x005 */ unsigned char level_max_hp; /* maximum HP from level growth; apply_entity_effects copies it to max_hp, doubled (capped at 255) under TALENT_HP_INCREASED */
    /* 0x006 */ unsigned short exp_reward; /* experience awarded for defeating this actor: init_monster_from_stats copies the species base, raise_entity_level and lower_entity_level recompute it (clamped to 0xFFFF), distribute_experience_awards shares it out */
    /* 0x008 */ ActorAbility abilities[ACTOR_ABILITY_COUNT]; /* ability slots for action codes 1..3 (action_flags & ACTOR_ACTION_CODE_MASK) */
    /* 0x011 */ unsigned char level; /* experience level; indexes the level experience table */
    /* 0x012 */ unsigned char ai_mode; /* enum FamiliarBehavior; movement handlers skip adjacent attacks from FAMILIAR_SUPPORTS on */
    /* 0x013 */ unsigned char species; /* monster species id (shared/monster_ids.h); init_monster_from_stats and the spawn factories store it */
    /* 0x014 */ unsigned int property_flags; /* template/property mask; resistance and class bits are documented in shared/actor_property_flags.h; unsigned by opposite-sign compile trial (every function identical, 24 value casts drop) */
    /* 0x018 */ int experience; /* accumulated experience, compared with the next-level requirement */
    /* 0x01C */ unsigned int state_flags; /* current side, attachment, movement and active-status bits; see shared/actor_status_flags.h; unsigned by opposite-sign compile trial (every function identical, 7 value casts drop) */
    /* 0x020 */ short attack_power; /* the attacker's power for one attack, not a base stat: prepare_directional_attack stores (current_attack + the weapon bonus) * 2 plus a random 0..2, damage resolution scales it for element and height before deriving the target HP delta, apply_spell_element_bonus takes the weapon part out again */
    /* 0x022 */ short defense_power; /* the target's defence for one hit, derived per hit: its current_defense plus the shield bonus (the weapon 0x0F0D passes the shield by in close combat), halved under the frog status and raised to 1 when zero; both damage functions read it as a signed value and halve the difference between attack and defence (copy_entity_record also copies it) */
    /* 0x024 */ unsigned char mp_fraction; /* low byte of the 8.8 current MP; spending, draining and feeding read and write mp_fraction..mp as one halfword, and a clamp to max_mp sets it to 0xFF */
    /* 0x025 */ unsigned char mp; /* current MP in whole points: the byte displays, max_mp clamps and empty-MP tests read */
    /* 0x026 */ unsigned char current_attack; /* current attack stat; restored from base_attack after temporary changes */
    /* 0x027 */ unsigned char current_defense; /* current defense stat; restored from base_defense after temporary changes */
    /* 0x028 */ unsigned char hp; /* current HP; damage may first accumulate in the signed delta at +0x64 */
    /* 0x029 */ unsigned char max_hp; /* effective maximum HP: level_max_hp, doubled by TALENT_HP_INCREASED and capped at 255 */
    /* 0x02A */ short facing; /* actor angle; 0x1000 units per turn, direction = (facing >> 9) & 7 */
    /* 0x02C */ ActorStatusSlot status[ACTOR_STATUS_SLOT_COUNT]; /* status id (ActorStatusId, 0 = empty) and signed duration/value per slot; zero value does not expire; advance_status_timers moves a nonzero value toward zero and clears the id on expiry */
    /* 0x034 */ char name[13]; /* the creature's name text, 13 bytes: copy_entity_record copies all 13 between actor records, build_entity_slot_snapshot takes them into the town monster record, party-member message text and the town status text print it from +0x34 */
    /* 0x041 */ unsigned char pending_experience_high; /* high byte of a pending experience award */
    /* 0x042 */ unsigned char pending_experience_low; /* low byte of a pending experience award */
    /* 0x043 */ unsigned char town_monster_slot; /* index into the stored town monster table (town_monsters[64], 0x54 bytes each) when below 0x40; above it enum TownMonsterSlotMark; random for a monster of the floor */
    /* 0x044 */ unsigned char taken_from_hut; /* 1 while the stored familiar is out of the town hut (merge_creature_abilities_and_state), 0 after its return */
    /* 0x045 */ unsigned char approach_direction; /* direction, relative to the player's facing, of the player-adjacent tile this actor keeps station on or approaches (target tile = player tile + dir_step[(approach_direction + player facing >> 9) & 7]); familiars load it from the saved familiar direction, init_monster_from_stats starts monsters at 6 */
    /* 0x046 */ unsigned short action_flags; /* action selection flags; bit 0x8000 is cleared after pending actor updates */
    /* 0x048 */ DungeonItemEntry carried_item; /* the item this actor carries and drops: defeat passes the whole entry to item spawning, the town shop row and the fusion copy use the same four bytes; kind zero means no item, and bit 0x20 of the last byte prevents the defeat drop (fusion preserves entries carrying it); whole-entry copies stay word views */
    /* 0x04C */ DungeonItemEntry *weapon; /* player: equipped sword/wand record pointer; actor snapshots serialize it as an index in the 20-slot item table */
    /* 0x050 */ struct DungeonItemEntry *shield; /* player: the equipped shield record, or null; actor snapshots serialize it as an index in the 20-slot item table */
    /* 0x054 */ int talent_flags; /* lasting abilities of the creature: enum ActorTalentFlags (shared/actor_property_flags.h) */
    /* 0x058 */ struct ObjectNodeHeader *previous_actor_header; /* previous live actor list entry: its ObjectNodeHeader (move_actor_after_in_turn_order and insert_node_before_primary_actor store node headers; readers take NODE_BODY) */
    /* 0x05C */ struct ObjectNodeHeader *next_actor_header; /* next live actor list entry: its ObjectNodeHeader (move_actor_after_in_turn_order and insert_node_before_primary_actor store node headers; readers take NODE_BODY) */
    /* 0x060 */ struct ActorRecord * target; /* borrowed actor-body target; while lifted, this is the carrier backlink rather than an attack target.
                                                    * Manoeva also keeps a floor item here. As a signed word: 0 is none, above 0 is the item's index in
                                                    * dungeon_ground_items plus one, and an actor's address is negative. update_manoeva_transform
                                                    * stores the index and spawn_manoeva_transform_stand_in tests the sign and reads it. */
    /* 0x064 */ short hp_delta; /* signed pending HP delta; effective HP is hp + hp_delta before applying queued damage */
    /* 0x066 */ unsigned char max_mp; /* effective maximum MP: level_max_mp, doubled by TALENT_MP_INCREASED and capped at 255 */
    /* 0x067 */ unsigned char route_entry_kind;
    /* 0x068 */ unsigned char base_attack; /* effective baseline attack: attack, doubled by TALENT_STRENGTH_INCREASED and capped at 255 */
    /* 0x069 */ unsigned char base_defense; /* effective baseline defense: defense, doubled by TALENT_HARD and capped at 255 */
    /* 0x06A */ short movement_facing; /* queued movement angle copied to facing; 0x1000 units per turn */
    /* 0x06C */ unsigned char turn_fraction; /* fractional turn progress: turn_speed, scaled by g_dungeon_status.turn_scale (0x100 is one), is added into turn_fraction..pending_turn_updates as one 8.8 halfword each turn (the same shape as mp_fraction..mp), 0x100 is one action; the idle reset clears it */
    /* 0x06D */ signed char pending_turn_updates; /* queued turn updates; update_actor_status_and_mp counts them down and, outside scripted scenes, advances the status timers once for each and spends the MP of a step for most species */
    /* 0x06E */ short turn_speed; /* 8.8 turns per game turn: apply_entity_effects sets 0x100, doubles it under the speed status and halves it when slowed; advance_actor_turn_fraction and the tile classifier multiply by it */
    /* 0x070 */ unsigned char evasion; /* added to the roll that lets the actor dodge; no routine that writes it was found */
    /* 0x071 */ unsigned char movement_queue_state; /* queued-path state/count, unsigned in most uses; the (s8) tests against 0 ask for the control bit 0x80, which update_actor_status_and_mp clears before processing */
    /* 0x072 */ signed char target_tile_x; /* target map column, in tiles */
    /* 0x073 */ signed char target_tile_y; /* target map row, in tiles */
    /* 0x074 */ unsigned char path_x[8]; /* queued path map columns; indexed by the path cursor the movement handlers keep at +0x8A */
    /* 0x07C */ unsigned char path_y[8]; /* queued path map rows, parallel to path_x */
    /* 0x084 */ unsigned char accuracy; /* the attacker's hit baseline: attack preparation adds (random % luck) * 4 and hits at 0x80 or more (a leather shield lowers the roll; a target with no MP, blind, paralyzed or asleep is not tested against this and has its own dodge test); try_attack_target_tile stores 0x80, the weapon tables 0x60..0x80, a thrown actor 0x78; many begin_* routines store it after prepare_directional_attack has made the roll, so that attack uses the older value; unsigned by opposite-sign compile trial (no function changes, and the 0x80 stores compile plain) */
    /* 0x085 */ unsigned char attack_bonus; /* attack bonus, from the weapon table of the player or set by a monster for its move, added to current_attack in damage preparation (get_clamped_attack_bonus pairs it with the weapon value) */
    /* 0x086 */ unsigned char defense_bonus; /* shield defense bonus read on the target (get_clamped_defense_bonus pairs it with the shield value); equip loads it from the shield table */
    /* 0x087 */ unsigned char speed_scale; /* apply_entity_effects sets 16, doubles it with TALENT_QUICK and under haste and halves it when slowed, as turn_speed; 0xFF on the actor of the menu preview: its effects take the height of their owner in place of the terrain's */
    /* 0x088 */ short ground_height; /* terrain height sampled beneath the actor, in world units */
    /* 0x08A */ short action_param; /* a value the current action keeps for itself. movement code keeps an index into path_x and path_y in it; others keep the facing to return to, a familiar slot, an item index, the steps of a throw, a height or an input mode */
} FamiliarRecord;

/* FamiliarRecord.speed_scale gives the speed multiplier or marks a menu preview. */
enum ActorSpeedScale {
    ACTOR_SPEED_SCALE_PREVIEW = -1, /* Use the preview actor’s height instead of sampling the terrain */
    ACTOR_SPEED_SCALE_NORMAL = 0x10, /* Start at normal speed before applying Quick, haste or slow */
};

/* FamiliarRecord.level determines whether the actor can level up and how fast its abilities grow. */
enum ActorLevelLimit {
    ACTOR_LEVEL_MAX = 99, /* The highest level */
    ACTOR_LEVEL_LIMIT = 100, /* One above the highest level */
};

/* FamiliarRecord.mp_fraction and mp form one unsigned 8.8 current MP value. */
enum MpFixedLimit {
    MP_FRACTION_MAX = 0xFF, /* Fill the low byte with the largest fraction of a point */
    MP_FIXED_MAX = 0xFFFF, /* Saturate the combined current MP bytes to their largest value */
    MP_FIXED_LIMIT = 0x10000, /* Upper end of the MP in fixed point */
};

/* Ability lookups return an index into FamiliarRecord.abilities or a failure marker. */
enum AbilitySlotResult {
    ABILITY_SLOT_NOT_FOUND = -1, /* No occupied slot matches the requested spell group or status effect */
};

/* The menus compare FamiliarRecord.town_monster_slot with this threshold. */
enum TownMonsterMenuLimit {
    /* At or above this slot, offer Free and use the alternate species name style */
    TOWN_MONSTER_FREE_THRESHOLD = 0x41,
};

/* Bounds for the byte stats of FamiliarRecord. */
enum ActorStatLimit {
    ACTOR_STAT_MAX = 0xFF, /* Highest value of HP, MP, attack, defense, agility and luck */
    ACTOR_STAT_LIMIT = 0x100, /* One above the largest value of a stat or of a gain */
};

#endif
