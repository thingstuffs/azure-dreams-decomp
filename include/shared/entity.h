#ifndef SHARED_ENTITY_H
#define SHARED_ENTITY_H

/* ActorRecord.movement_queue_state */
#define PATH_CHOICE_OPEN 0x80 /* the actor has not chosen its move for this turn */
#define PATH_LENGTH_MASK 0x7F /* number of tiles queued in path_x and path_y; `&= PATH_LENGTH_MASK` closes the choice */

/* ActorRecord.action_work.player.input_flags. The upper four bits hold the last diagonal of the direction pad, while triangle is held. */
#define PLAYER_LANDING_DUE 0x1 /* in the air: the landing frames follow */
#define PLAYER_ON_GROUND 0x10
#define PLAYER_CROSS_HELD 0x40 /* the cross button must be let go before it counts again */
#define PLAYER_PICKUP_DUE 0x80 /* an item was picked up; its animation follows */
#define PLAYER_WAKE_DUE 0x100 /* the monsters nearby will be woken */
#define PLAYER_ON_MENU_TILE 0x200 /* the tile opens a menu, as an elevator does */
#define PLAYER_TURNING 0x400 /* still turning, one step a frame, toward the direction pressed; walks after it */
#define PLAYER_AIRBORNE 0x800 /* was above the ground in the last frame */

/* ActorRecord.action_state_flags. The bits from 0x1000 up differ from species to species; its header names them. Bit 0x1 also has other
 * uses: hop frames shown (movement_path_g00371.c), attack running (Manoeva). */
#define ACTION_ABILITY_ALLOWED 0x1 /* this turn's roll lets the actor use an ability */
#define ACTION_FACING_ROUNDED_UP 0x2 /* the target's direction is a little below the facing chosen: detours turn to the lower side first */
#define ACTION_NO_LANDING 0x4 /* the actor passes through the ground */
#define ACTION_NO_GRAVITY 0x8 /* height speed is not increased by falling */
#define ACTION_ABILITY_WAS_ALLOWED 0x10 /* an earlier roll allowed an ability, used or not: outside the party the next ones succeed 16 times less often */
#define ACTION_SPELL_RELEASED 0x80 /* the caster lets the waiting spell effect start */
#define ACTION_ROLL_WON 0x100 /* this turn's one-in-n ability roll succeeded */
#define ACTION_WAS_OFFSCREEN 0x400 /* the frame for the present facing is chosen when the sprite comes into view */
#define PLAYER_ATTACK_JOINED 0x1000 /* player only: an ally acts together with this attack */
#define PLAYER_ATTACK_JOINABLE 0x2000 /* player only: the attack has begun and has not struck yet */

#define MP_POINTS(n) ((n) * 0x100) /* n MP, in the 1/256 MP of ActorRecord.mp_fraction and mp together */

#define MP_PER_STEP_OR_WAIT 4 /* 1/64 MP: the usual cost of a step or of waiting; some species pay another, attacks and spells have their own */

/* ActorRecord.accuracy: an attack adds four times its luck roll and hits at 0x80 or more; against the player with shield 2 a
 * quarter is taken off the sum. A helpless target is not missed this way, but its own luck roll can dodge the blow. */
#define ACCURACY_NORMAL 0x7C /* without that shield it misses only when the luck roll is 0 */
#define ACCURACY_FULL 0x80 /* without that shield it needs no luck roll */

#define ATTACK_HEIGHT_REACH 0x40 /* an attack finds a target whose height differs by less than this; the attack checks let the limit itself pass */

#define SPELL_CAST_SCAN_TILES 16 /* tiles ahead in which a caster first looks for a target; the range of the spell itself is DefEntry.range */

/* ActorRecord.height_offset of most species with ACTOR_HOVERING, in world units; up is negative. The height is left alone
 * from HOVER_HEIGHT - HOVER_BAND to HOVER_HEIGHT and brought back by HOVER_STEP outside. Kid and Kraken add the terrain
 * under them. Garuda, Cyclone, Flame, Zu and Univern have a band of their own; after a fast turn some of them are set to
 * HOVER_HEIGHT too. */
#define HOVER_HEIGHT (-0x20)
#define HOVER_BAND 8
#define HOVER_STEP 8 /* per call of the routine that runs once a frame */

#define FALL_SPEED_PER_TICK 0x14000 /* fall speed added per frame and tick in the air: 1.25 world units, in 1/65536 */

#include "game.h" /* ActorAbility */
#include "shared/actor_status.h"
#include "sdk/libgte_matrix.h"
#include "shared/dungeon_item_entries.h" /* DungeonItemEntry (ActorRecord.carried_item) */

struct DungeonItemEntry;

/* Object-system records of the DUNGEON and TOWN object pools. An object is a 0x20-byte ObjectNodeHeader
 * (shared/object_node.h) followed by a body that depends on its callback; the node's +0x08 and +0x0C slots
 * point at separate position (ObjectPosition) and sprite (SpriteFrameState) records. The records the game
 * allocates are ObjectPosition (0x18), ActorRecord (0xBC, the pooled actor body) and PlayerRecord (0x12C, the
 * static player body, which is ActorRecord plus a player tail).
 * EntityRec (below) is only the legacy overlaid view, a union of records that share offsets (motion x/y/z at
 * 0x00..0x17 overlap actor stats, sprite tile bytes at 0x24 overlap the actor's MP). It remains where the
 * record kind is not yet known, in effect payloads and in copies of that code. New code must use the split
 * records; do not add members to EntityRec. */

/* One position component stored as a 16.16 word; position initializers and motion updates write it. */
/* UNION: src/town/minigame/update_snowball_minigame_actor.c:61-62 advances the full position word
 * through src/town/player/position/add_motion_deltas_to_position.c:9-11 and compares its signed
 * integer half with the ground height. src/town/minigame/initialize_snowball_minigame.c:108-112
 * allocates the actor node and installs the update. src/engine/node/allocate_list_node.c:53-55
 * sets that node's position, which src/engine/node/run_active_node_callbacks.c:27 passes to the updater. This covers both members.
 * Where a read needs the unsigned integer half, it uses a value cast. */
typedef union Fixed1616 {
    int v; /* complete signed 16.16 value */
    struct { unsigned short frac; /* low 16 fractional bits */ short i; /* signed integer part, read by terrain and tile queries */ } w;   /* w.i: the integer half, read as a signed halfword */
} Fixed1616;

/* A 16.16 value with an unsigned integer half for separately stored values.
 * UNION: FallingParticleEffectBody advances its own unk_1C value at
 * src/dungeon/effect/particle/update_random_particle_field.c:218 and copies both coordinate words
 * to the impact node at src/dungeon/effect/particle/update_random_particle_field.c:240-241.
 * The terrain query at src/dungeon/effect/particle/update_random_particle_field.c:222-223 reads
 * the unsigned integer halves of those fields. */
typedef union UFixed1616 {
    int v; /* complete 16.16 value */
    struct { unsigned short frac; /* low 16 fractional bits */ unsigned short i; /* integer part, read unsigned */ } w;
} UFixed1616;

/* ObjectPosition: the 0x18-byte position and motion record that an object node points at through
 * ObjectNodeHeader.unk_08 (split out of EntityRec). Node allocation places it at node+0xDC, +0xE8, +0xF4 or
 * +0x10C according to the flags (payload - 0x18). The static player and town scene nodes point it at
 * D_80083780, which initialize_dungeon_actor clears with six words. add_motion_deltas_to_position adds each
 * velocity word to the matching coordinate (other views call them velocityX/Y/Z). The first six words have
 * the layout of the legacy EntityRec view. */
/* World position and motion owned through ObjectNodeHeader.position.
 * Pooled storage lasts until node retirement; scene setup clears the separate static player position. */
typedef struct ObjectPosition {
    /* 0x00 */ Fixed1616 x; /* world X, signed 16.16; tile centers are tile * 64 + 32 */
    /* 0x04 */ Fixed1616 y; /* world Y on the ground plane, signed 16.16 */
    /* 0x08 */ Fixed1616 z; /* world height, signed 16.16; integer half is used for terrain queries */
    /* 0x0C */ Fixed1616 velocity_x; /* X increment per motion update, in the same 16.16 units as x */
    /* 0x10 */ Fixed1616 velocity_y; /* Y increment per motion update, in the same 16.16 units as y */
    /* 0x14 */ Fixed1616 velocity_z; /* height increment per motion update, in the same 16.16 units as z */
} ObjectPosition;                                  /* 0x18 */

/* EntityRec: the legacy overlaid view (see above), 0x12C bytes. */
/* Legacy overlay used where the backing record kind is unresolved; it has no independent allocation.
 * The actual owner determines field meaning and lifetime: actor +0x24 is MP, sprite +0x24 is a tile column. */
typedef struct EntityRec {
    /* 0x000 */ Fixed1616 x;                      /* world x, 16.16; the integer half is often read on its own (tile*64+32 in spawn_floor_monster_from_table) */
    /* 0x004 */ Fixed1616 y;                      /* world y (the second ground axis; dirStepY pairs with it) */
    /* 0x008 */ Fixed1616 z;                      /* height: compared with the ground height func_800BCB04 returns (func_807B0110) */
    /* 0x00C */ int unk_0C; /* overlays ObjectPosition.velocity_x and packed ActorRecord ability bytes; owner determines meaning */
    /* 0x010 */ unsigned int unk_10; /* overlays ObjectPosition.velocity_y and ActorRecord template bytes; some users read individual bytes */
    /* 0x014 */ int flags14; /* overlays ObjectPosition.velocity_z and ActorRecord property flags; not a universal flag word */
    /* 0x018 */ int unk_18;                       
    /* 0x01C */ int flags1C;                      /* the actor status bit word (ActorRecord.flags1C, shared/actor_status_flags.h) under the legacy view */
    /* 0x020 */ short unk_20;                     
    /* 0x022 */ unsigned char pad_22[2];          
    /* 0x024 */ unsigned char tileX; /* tile-column spelling in legacy consumers; the actor layout has fractional MP at this offset */
    /* 0x025 */ unsigned char tileY; /* tile-row spelling in legacy consumers; the actor layout has whole MP at this offset */
    /* 0x026 */ unsigned char unk_26;             
    /* 0x027 */ unsigned char unk_27;             
    /* 0x028 */ unsigned char unk_28; /* actor users read current HP here; sprite users read an animation/resource handle at the same offset */
    /* 0x029 */ unsigned char unk_29;             
    /* 0x02A */ short facing;                     /* as_s16 692: `(viewAngle + facing + 0x100) >> 9 & 7` picks the 8-way sprite; set to direction << 9 */
    /* 0x02C */ short unk_2C;                     
    /* 0x02E */ unsigned char pad_2E[4];          
    /* 0x032 */ short unk_32;                     
    /* 0x034 */ unsigned char pad_34[13];         
    /* 0x041 */ signed char unk_41;               
    /* 0x042 */ signed char unk_42;               
    /* 0x043 */ unsigned char unk_43;             
    /* 0x044 */ unsigned short unk_44;            /* whole word read 3x (view) */
    /* 0x046 */ unsigned short unk_46;            /* at02_u16 282: bit 15 cleared (&= 0x7FFF) */
    /* 0x048 */ unsigned char unk_48;             /* s32/s8/u8 views */
    /* 0x049 */ unsigned char unk_49;             
    /* 0x04A */ unsigned char unk_4A;             
    /* 0x04B */ unsigned char unk_4B;             
    /* 0x04C */ void * unk_4C;                    /* as_pv 4 / s32 3 */
    /* 0x050 */ unsigned short unk_50;            /* u16 / pointer / s32 views */
    /* 0x052 */ unsigned short unk_52;            
    /* 0x054 */ int unk_54;                       
    /* 0x058 */ void * unk_58;                    
    /* 0x05C */ void *unk_5C;                     
    /* 0x060 */ void * target;                    /* as_pv 41: the entity an action targets (func_80CC266C stores the chosen neighbour) */
    /* 0x064 */ short unk_64;                     /* as_s16 63 / u16 3 */
    /* 0x066 */ unsigned char pad_66[2];          
    /* 0x068 */ unsigned char unk_68;             
    /* 0x069 */ unsigned char unk_69;             
    /* 0x06A */ unsigned short unk_6A;            /* as_u16 93 / s16 7: (unk_6A >> 9) & 7 is a direction */
    /* 0x06C */ unsigned char pad_6C[1];          
    /* 0x06D */ signed char unk_6D;               /* as_s8 74+65 / u8 47+80 (A/B in REPORT) */
    /* 0x06E */ unsigned char pad_6E[3];          
    /* 0x071 */ unsigned char unk_71;             /* as_u8 50+78 / s8 2 */
    /* 0x072 */ signed char unk_72;               
    /* 0x073 */ signed char unk_73;               
    /* 0x074 */ unsigned char pad_74[16];         
    /* 0x084 */ unsigned char unk_84; /* the ActorRecord.accuracy byte (unsigned by its sign trial); no EntityRec user reads it */
    /* 0x085 */ signed char unk_85;               
    /* 0x086 */ unsigned char pad_86[2];          
    /* 0x088 */ short unk_88;                     
    /* 0x08A */ short unk_8A;                     
    /* 0x08C */ unsigned char pad_8C[10];         
    /* 0x096 */ unsigned short unk_96;            
    /* 0x098 */ unsigned short unk_98;            
    /* 0x09A */ unsigned char unk_9A;             
    /* 0x09B */ unsigned char unk_9B;             
    /* 0x09C */ unsigned char pad_9C[8];          
    /* 0x0A4 */ int unk_A4;                       /* s32 / s16+2 / u16+2 views (Rec_D_800814A8 reads +2 as u16) */
    /* 0x0A8 */ unsigned char unk_A8;             /* Rec_D_800814A8 */
    /* 0x0A9 */ unsigned char pad_A9[1];          
    /* 0x0AA */ short unk_AA;                     
    /* 0x0AC */ void * unk_AC;                    /* Rec_D_800814A8 */
    /* 0x0B0 */ void * unk_B0;                    /* Rec_D_800814A8 */
    /* 0x0B4 */ unsigned char pad_B4[20];         
    /* 0x0C8 */ void * unk_C8;                    
    /* 0x0CC */ unsigned char pad_CC[6];          
    /* 0x0D2 */ unsigned char unk_D2;             
    /* 0x0D3 */ unsigned char pad_D3[5];          
    /* 0x0D8 */ int unk_D8;                       
    /* 0x0DC */ unsigned char pad_DC[20];         
    /* 0x0F0 */ void *unk_F0;                    /* selected four-byte item entry, or null */
    /* 0x0F4 */ int unk_F4;                       /* Rec_D_800814A8 */
    /* 0x0F8 */ unsigned char pad_F8[10];         
    /* 0x102 */ unsigned char unk_102;            /* Rec_D_800814A8 */
    /* 0x103 */ unsigned char pad_103[1];         
    /* 0x104 */ int unk_104;                      
    /* 0x108 */ unsigned char pad_108[4];         
    /* 0x10C */ unsigned short unk_10C;           /* Rec_D_800814A8 */
    /* 0x10E */ unsigned char pad_10E[2];         
    /* 0x110 */ struct DungeonItemEntry *unk_110; /* player: item whose use is deferred (PlayerRecord.pending_item_action) */
    /* 0x114 */ int unk_114;                      /* word stores 0x202080 / 0x802020 before item-effect dispatch */
    /* 0x118 */ unsigned char pad_118[12];        
    /* 0x124 */ void *unk_124;                   /* linked record; flags read after null check */
    /* 0x128 */ int unk_128;                      
} EntityRec;

/* ActorRecord: the body of a live actor (monster, familiar or the player), the 0xBC bytes after a 0x20-byte
 * ObjectNodeHeader in a pooled 0x124-byte node allocated with flags 0x112. reset_node_pool steps by 0x124,
 * and allocate_list_node puts the ObjectPosition at node+0xDC and the SpriteFrameState at node+0xF4, so
 * actor+0xBC is already the position record.
 * +0x00..+0x14 are the level stats, the three ability slots and the template flag word that
 * init_monster_from_stats seeds from the species' MonsterInitialStats (same layout up to +0x13). They are not
 * world coordinates, which are in the separate ObjectPosition. +0x24 and +0x25 are MP, not tile coordinates,
 * which belong to the sprite. Members whose use is unknown stay unk_. The last five words depend on the actor
 * and action. */
struct ActorRecord;
struct SpriteFrameState;

/* Actor action handler stored at ActorRecord +0x8C. The actor update dispatchers call it as
 * handler(body, position, sprite, body): the actor body, its node's ObjectPosition and SpriteFrameState,
 * and the body again as the actor whose statistics the handler reads. */
typedef void (*ActorActionHandler)(struct ActorRecord *body, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* The same call on the player's record, whose fields past the shared ActorRecord the routine may read. */
struct PlayerRecord;
typedef void (*PlayerActionHandler)(struct PlayerRecord *player, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite, struct ActorRecord *actor);

/* Two signed halfwords of a 4-byte action-scratch slot (+0xA4/+0xAC/+0xB0/+0xB4). */
typedef struct ActorScratchHalves {
    short low;
    short high;
} ActorScratchHalves;

/* Live monster, familiar or player statistics and action state.
 * allocate_list_node owns pooled bodies; init_monster_from_stats seeds monster template bytes. */
typedef struct ActorRecord {
    /* 0x000 */ unsigned char attack; /* attack stat: level-up grows it from the species growth row, the attack item adds one; apply_entity_effects derives base_attack from it */
    /* 0x001 */ unsigned char defense; /* defense stat: level-up grows it, the defense item adds one; apply_entity_effects derives base_defense from it */
    /* 0x002 */ unsigned char agility; /* agility stat: level-up grows it; the speed item adds one up to 0xFF and reports "agility increased"; no other consumer of this byte found */
    /* 0x003 */ unsigned char luck; /* luck stat: chance rolls take a random value modulo it and skip the roll at zero; level-up grows it, the luck item adds one; the player's swings with a sine each turn (lower while cursed); prepare_directional_attack adds (random % attacker luck) * 4 to the hit baseline, takes luck >> 6 (>> 1 when angry) as the critical chance and rolls the target's luck for the dodge */
    /* 0x004 */ unsigned char level_max_mp; /* maximum MP from level growth; apply_entity_effects copies it to max_mp, doubled (capped at 255) under TALENT_MP_INCREASED */
    /* 0x005 */ unsigned char level_max_hp; /* maximum HP from level growth; apply_entity_effects copies it to max_hp, doubled (capped at 255) under TALENT_HP_INCREASED */
    /* 0x006 */ unsigned short exp_reward; /* experience awarded for defeating this actor: init_monster_from_stats copies the species base, raise_entity_level and lower_entity_level recompute it (clamped to 0xFFFF), distribute_experience_awards shares it out */
    /* 0x008 */ ActorAbility abilities[3]; /* ability slots for action codes 1..3 (action_flags & ACTOR_ACTION_CODE_MASK) */
    /* 0x011 */ unsigned char level; /* experience level; indexes the level experience table */
    /* 0x012 */ unsigned char ai_mode; /* familiar's Change AI setting; movement handlers skip adjacent attacks at 2 or higher */
    /* 0x013 */ unsigned char species; /* monster species id (shared/monster_ids.h); init_monster_from_stats and the spawn factories store it */
    /* 0x014 */ unsigned int flags14; /* template/property mask; resistance and class bits are documented in shared/actor_property_flags.h; unsigned by opposite-sign compile trial (every function identical, 24 value casts drop) */
    /* 0x018 */ int experience; /* accumulated experience, compared with the next-level requirement */
    /* 0x01C */ unsigned int flags1C; /* current side, attachment, movement and active-status bits; see shared/actor_status_flags.h; unsigned by opposite-sign compile trial (every function identical, 7 value casts drop) */
    /* 0x020 */ short attack_power; /* the attacker's power for one attack, not a base stat: prepare_directional_attack stores (current_attack + the weapon bonus) * 2 plus a random 0..2, damage resolution scales it for element and height before deriving the target HP delta, apply_spell_element_bonus takes the weapon part out again */
    /* 0x022 */ short defense_power; /* the target's defence for one hit, derived per hit: its current_defense plus the shield bonus, halved under the frog status and raised to 1 when zero; both damage functions read it signed and use an unsigned halfword before the frog-status shift (copy_entity_record also copies the halfword with the actor snapshot) */
    /* 0x024 */ unsigned char mp_fraction; /* low byte of the 8.8 current MP; spending, draining and feeding read and write mp_fraction..mp as one halfword, and a clamp to max_mp sets it to 0xFF */
    /* 0x025 */ unsigned char mp; /* current MP in whole points: the byte displays, max_mp clamps and empty-MP tests read */
    /* 0x026 */ unsigned char current_attack; /* current attack stat; restored from base_attack after temporary changes */
    /* 0x027 */ unsigned char current_defense; /* current defense stat; restored from base_defense after temporary changes */
    /* 0x028 */ unsigned char hp; /* current HP; damage may first accumulate in the signed delta at +0x64 */
    /* 0x029 */ unsigned char max_hp; /* effective maximum HP: level_max_hp, doubled under a status bit and capped at 255 */
    /* 0x02A */ short facing; /* actor angle; 0x1000 units per turn, direction = (facing >> 9) & 7 */
    /* 0x02C */ ActorStatusSlot status[4]; /* status id (ActorStatusId, 0 = empty) and signed duration/value per slot; zero value does not expire; advance_status_timers moves a nonzero value toward zero and clears the id on expiry */
    /* 0x034 */ char name[13]; /* the creature's name text, 13 bytes: copy_entity_record copies all 13 into the town snapshot, party-member message text and the town status text print it from +0x34 */
    /* 0x041 */ signed char pending_experience_high; /* high byte of a pending experience award */
    /* 0x042 */ signed char pending_experience_low; /* low byte of a pending experience award */
    /* 0x043 */ unsigned char town_monster_slot; /* index into the stored town monster table (town_monsters[64], 0x54 bytes each) when below 0x40; 0xFD..0xFF mark dungeon-made familiars (0xFF: released, 0xFE: vanished) */
    /* 0x044 */ unsigned char unk_44; /* copied with the actor snapshot or cleared before it is taken; no other reader */
    /* 0x045 */ unsigned char approach_direction; /* direction, relative to the player's facing, of the player-adjacent tile this actor keeps station on or approaches (target tile = player tile + dir_step[(approach_direction + player facing >> 9) & 7]); familiars load it from the saved familiar direction, init_monster_from_stats starts monsters at 6 */
    /* 0x046 */ unsigned short action_flags; /* action selection flags; bit 0x8000 is cleared after pending actor updates */
    /* 0x048 */ DungeonItemEntry carried_item; /* the item this actor carries and drops: defeat passes the whole entry to item spawning, the town shop row and the fusion copy use the same four bytes; kind zero means no item, and bit 0x20 of the last byte prevents the defeat drop (fusion preserves entries carrying it); whole-entry copies stay word views */
    /* 0x04C */ DungeonItemEntry *weapon; /* player: equipped sword/wand record pointer; actor snapshots serialize it as an index in the 20-slot item table */
    /* 0x050 */ struct DungeonItemEntry *shield; /* player: the equipped shield record, or null; actor snapshots serialize it as an index in the 20-slot item table */
    /* 0x054 */ int status_flags; /* lasting abilities of the creature: enum ActorTalentFlags (shared/actor_property_flags.h) */
    /* 0x058 */ struct ObjectNodeHeader *previous_actor_header; /* previous live actor list entry: its ObjectNodeHeader (check_entity_relation and insert_node_before_primary_actor store node headers; readers take NODE_BODY) */
    /* 0x05C */ struct ObjectNodeHeader *next_actor_header; /* next live actor list entry: its ObjectNodeHeader (check_entity_relation and insert_node_before_primary_actor store node headers; readers take NODE_BODY) */
    /* 0x060 */ struct ActorRecord * target; /* borrowed actor-body target; while lifted, this is the carrier backlink rather than an attack target.
                                                    * Manoeva also keeps a floor item here. As a signed word: 0 is none, above 0 is the item's index in
                                                    * dungeon_ground_items plus one, and an actor's address is negative. update_manoeva_transform
                                                    * stores the index and spawn_manoeva_from_record tests the sign and reads it. */
    /* 0x064 */ short hp_delta; /* signed pending HP delta; effective HP is hp + hp_delta before applying queued damage */
    /* 0x066 */ unsigned char max_mp; /* effective maximum MP: level_max_mp, doubled under a status bit and capped at 255 */
    /* 0x067 */ unsigned char unk_67;
    /* 0x068 */ unsigned char base_attack; /* effective baseline attack: attack, doubled under a status bit and capped at 255 */
    /* 0x069 */ unsigned char base_defense; /* effective baseline defense: defense, doubled under a status bit and capped at 255 */
    /* 0x06A */ short movement_facing; /* queued movement angle copied to facing; 0x1000 units per turn */
    /* 0x06C */ unsigned char turn_fraction; /* fractional turn progress: turn_speed is added into turn_fraction..pending_turn_updates as one 8.8 halfword each turn (the same shape as mp_fraction..mp), 0x100 is one action; the idle reset clears it */
    /* 0x06D */ signed char pending_turn_updates; /* queued turn updates; update_actor_status_and_mp spends MP and advances status timers once per decrement */
    /* 0x06E */ short turn_speed; /* 8.8 turns per game turn: apply_entity_effects sets 0x100, doubles it under the speed status and halves it when slowed; apply_scaled_entity_velocity and the tile classifier multiply by it, nothing accumulates it */
    /* 0x070 */ unsigned char unk_70;
    /* 0x071 */ unsigned char movement_queue_state; /* queued-path state/count, unsigned in most uses; the (s8) tests against 0 ask for the control bit 0x80, which update_actor_status_and_mp clears before processing */
    /* 0x072 */ signed char target_tile_x; /* target map column, in tiles */
    /* 0x073 */ signed char target_tile_y; /* target map row, in tiles */
    /* 0x074 */ unsigned char path_x[8]; /* queued path map columns; indexed by the path cursor the movement handlers keep at +0x8A */
    /* 0x07C */ unsigned char path_y[8]; /* queued path map rows, parallel to path_x */
    /* 0x084 */ unsigned char accuracy; /* the attacker's hit baseline: attack preparation adds (random % luck) * 4 and hits at 0x80 or more; try_attack_target_tile stores 0x80, the weapon tables 0x60..0x80, a thrown actor 0x78; many begin_* routines store it after prepare_directional_attack has made the roll, so that attack uses the older value; unsigned by opposite-sign compile trial (no function changes, and the 0x80 stores compile plain) */
    /* 0x085 */ signed char attack_bonus; /* weapon attack bonus added to current_attack in damage preparation (get_clamped_adjusted_value pairs it with the weapon value); sign not yet trialled; declared signed, the only reader loads it unsigned through a view */
    /* 0x086 */ unsigned char defense_bonus; /* shield defense bonus read on the target (get_shield_defense_bonus pairs it with the shield value); equip loads it from the shield table */
    /* 0x087 */ unsigned char unk_87;
    /* 0x088 */ short ground_height; /* terrain height sampled beneath the actor, in world units */
    /* 0x08A */ short action_param; /* a value the current action keeps for itself. 32 of the 72 routines that use it keep an index into path_x and path_y;
                                      * others keep the facing to return to, a familiar slot, an item index, the steps of a throw, a height or an input mode */
    /* 0x08C */ union {
        void *address; /* imported entry points */
        ActorActionHandler handler; /* called with body, position, sprite and the same body */
        PlayerActionHandler player_handler; /* the player's control routines, installed by the player's own actions; called with the player's record */
    } action_callback; /* the routine run each frame for the current action */
    /* UNION: update_actor_gravity adds the fall speed to the whole 16.16 word of its actor (value) and, when
     * the actor meets the ground, stores the integer half alone (parts.high) on the same actor. A store into
     * half of the word has no plain spelling. The layout is that of Fixed1616. */
    /* 0x090 */ union {
        int value;
        struct { unsigned short low; short high; } parts;
    } height_offset; /* height above ground_height: gravity and movement add velocity_z to the word and its high half to ground_height for motion z; the high half is signed (unsigned reads take value casts) */
    /* 0x094 */ short sprite_direction; /* the sprite direction frame shown, ((view angle + facing + 0x100) >> 9) & 7; the frame is reselected when it changes */
    /* 0x096 */ short action_timer; /* timed movement uses -1 to wait for animation flags and zero when the wait ends */
    /* 0x098 */ unsigned short action_state_flags;
    /* 0x09A */ unsigned char action_id; /* action-table selector */
    /* 0x09B */ unsigned char action_phase; /* phase within the selected action */
    /* 0x09C */ signed char route_room; /* room index of the exit the actor routes toward; select_actor_route_target keeps the target while the sprite's room matches it */
    /* 0x09D */ signed char fall_ticks; /* ticks spent airborne: the gravity update adds it times 0x14000 to the fall speed, increments it while airborne and clears it on contact */
    /* 0x09E */ short action_count; /* a count of the current action: ticks of a bob, frames left in a move, number of child nodes.
                                      * The player keeps the view direction, 0 to 7, for resolve_player_input_facing */
    /* UNION: advance_kewne_ellipse_attack reads and writes the high half and updates the whole word
     * of the one body it is called with.
     * Other actions keep a child node here. Maximum and Naplass retain a SentinelSpriteNode,
     * while Cyclone keeps the node returned by create_directional_render_object. */
    /* 0x0A0 */ union {
        int height; /* 16.16 height added to height_offset or taken from it */
        struct { short ticks; short high; } parts; /* ticks: wait or bob step; high: whole units of height */
        struct { short pad; short input_flags; } player; /* the player only: flags of the input handlers */
        void *effect_node; /* borrowed until the action releases its child */
    } action_work; /* work word of the current action */
    /* UNION: wait_death_status_and_animate reads the high half of its body (halves.high), copies the whole
     * word (height) and then clears the high half alone, all on the one body it is called with;
     * select_creature_action_and_target reads the high half and its top byte (bytes[3]) on one creature. The
     * address and child_nodes members are pointer views of the same word that other action handlers keep
     * here; no overlapping use of those on one body is cited. */
    /* 0x0A4 */ union {
        int height; /* 16.16 height added to height_offset or taken from it; landing adds the fall up here */
        ActorScratchHalves halves;
        unsigned char bytes[4];
        void *address; /* kraken links its child ObjectNodeHeader through this scratch slot */
        struct ObjectNodeHeader *child_nodes[1]; /* the child node a spawner allocates and keeps here, indexed by its loop below action_count, which kid, univern and kraken set to 1. Flame keeps three, in this word and the two after it, and reads all three through this member */
    } action_data; /* second work word of the current action */
    /* UNION: initialize_dungeon_actor sets both player anchors to the embedded actor.
     * Of 182 reviewed spell and familiar accesses, 103 have trace rows, all on the player
     * body. The other 79 follow player pointers in source. Pooled actors use these
     * five words as action scratch. */
    /* 0x0A8 */ union {
        struct {
            /* 0x0A8 */ unsigned char attack_spell_id; /* Set by spell effects and cleared after the attack. */
            /* 0x0A9 */ unsigned char attack_spell_variant; /* Scales the chance of blindness. */
            /* 0x0AA */ unsigned char pad_AA[2];
            /* Deployment fills slots 0 and 1. The detach scan checks all four slots,
             * and handle_player_input selects a slot with a two-bit index. */
            /* 0x0AC */ struct ActorRecord *familiars[4];
        } player;
        /* UNION: The action handler selects the scratch layout. The movement and attack
         * handlers of a given monster share its body. For example, submerge_u_boat
         * stores the effect node and clears the steps that update_u_boat_wall_following
         * reads. Its effect also follows the owner back to those same steps. */
        union {
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short unk_AA;
                /* UNION: advance_damage_effect_and_particles sends the color word to the spawner
                 * and updates its three components on the same actor. The movement handler
                 * update_actor_callbacks_movement_and_terrain adds to the word and reads its
                 * high half. Other handlers use this slot for a borrowed pointer. */
                /* 0x0AC */ union ActorScratchAC {
                    void *address;
                    int value;
                    ActorScratchHalves halves;
                    struct {
                        unsigned char mode; /* Red in the damage fade. */
                        unsigned char action_marker; /* Handler scratch: action marker or damage fade green. */
                        unsigned char effect_state; /* Handler scratch: creature effect state or damage fade blue. */
                        unsigned char motion_flag; /* Handler scratch: Beldo movement flag; the Golem height arc keeps its own flag here. */
                    } parts;
                } unk_AC; /* callback scratch */
                /* 0x0B0 */ void *unk_B0;
                /* UNION: update_flame_motion_and_facing adds to the whole bob offset and
                 * subtracts its signed integer half from the drawn height on the same actor.
                 * Ghosh uses the bytes for script progress. */
                /* 0x0B4 */ union ActorScratchB4 {
                    int value;
                    ActorScratchHalves halves; /* plain signed halves: a choice, no use found that tells the sign */
                    struct {
                        unsigned char mode; /* Ghosh action counter. */
                        unsigned char submerged; /* The byte of u_boat.submerged; nothing uses it by this path. */
                        signed char unk_B6; /* Handler scratch: the scripted Ghosh creator sets it and descent clears it. */
                        unsigned char pad_B7; /* Handler scratch: the last byte of the shared word. */
                    } parts;
                } unk_B4; /* callback scratch */
                /* 0x0B8 */ unsigned char unk_B8;
                /* 0x0B9 */ unsigned char unk_B9;
                /* 0x0BA */ unsigned char unk_BA;
                /* 0x0BB */ unsigned char unk_BB;
            } common;
            struct {
                /* 0x0A8 */ int jump_height; /* accumulated vertical motion, 16.16 */
            } ashra;
            struct {
                /* 0x0A8 */ unsigned char recalled_slot_plus_one; /* zero until recall */
                /* 0x0A9 */ unsigned char slot;
            } pulunpa;
            struct {
                /* 0x0A8 */ struct ObjectNodeHeader *tint_effect;
                /* 0x0AC */ short unk_AC;
            } snowman;
            struct {
                /* 0x0A8 */ struct ObjectNodeHeader *effect; /* tint node retained across the replacement */
            } arachne;
            struct {
                /* 0x0A8 */ int velocity_step_x;
                /* 0x0AC */ int velocity_step_y;
                /* 0x0B0 */ short saved_facing;
                /* 0x0B2 */ short charge_ticks;
            } kewne;
            struct {
                /* 0x0A8 */ int velocity_step_x;
                /* 0x0AC */ int velocity_step_y;
                /* 0x0B0 */ int event_flags;
                /* 0x0B4 */ short unk_B4;
                /* 0x0B6 */ short unk_B6;
                /* 0x0B8 */ unsigned char event_state;
                /* 0x0B9 */ unsigned char event_started;
            } kewne_uncached;
            struct {
                /* 0x0A8 */ int saved_motion;
                /* 0x0AC */ int velocity;
                /* 0x0B0 */ int acceleration;
                /* 0x0B4 */ int unk_B4;
                /* 0x0B8 */ short unk_B8;
            } death;
            struct {
                unsigned char pad_A8[12];
                /* 0x0B4 */ union ActorScratchB4 bob_offset;
                /* 0x0B8 */ unsigned short bob_frame;
                /* 0x0BA */ short unk_BA;
            } flame;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ short correction_count;
                /* 0x0AE */ short timer;
                /* 0x0B0 */ short base_clut;
                /* 0x0B2 */ short offset; /* spell height or target distance in tiles */
                /* 0x0B4 */ int saved_color;
                /* 0x0B8 */ unsigned short saved_clut;
                /* 0x0BA */ unsigned short saved_tpage;
            } cyclone;
            struct {
                /* 0x0A8 */ short tile_x; /* the tile where the dropped item comes to rest */
                /* 0x0AA */ short tile_y;
            } picket_drop;
            struct {
                /* 0x0A8 */ struct ActorRecord *target; /* the actor that Garuda takes away */
                /* 0x0AC */ ActorActionHandler saved_handler;
                /* 0x0B0 */ short move_ticks;
                /* 0x0B2 */ short bob_phase;
            } garuda;
            struct {
                /* 0x0A8 */ short origin_x;
                /* 0x0AA */ short origin_y;
                /* 0x0AC */ SVECTOR sum; /* sprite attachment offset plus world position */
            } viper;
            struct {
                /* 0x0A8 */ short ticks;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ struct ObjectNodeHeader *effect;
                /* 0x0B0 */ unsigned char state;
                /* 0x0B1 */ unsigned char step;
                /* 0x0B2 */ unsigned char substep;
                /* 0x0B3 */ unsigned char phase;
                /* 0x0B4 */ unsigned char mode;
                /* 0x0B5 */ unsigned char submerged; /* only the periscope is above the floor */
                /* 0x0B6 */ short saved_x;
                /* 0x0B8 */ unsigned short saved_y;
                /* 0x0BA */ unsigned short saved_ground_height;
            } u_boat;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ struct ObjectNodeHeader *effect;
                /* 0x0B0 */ short angle_step;
            } unicorn;
            struct {
                /* 0x0A8 */ short bob_frame;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ struct ObjectNodeHeader *effect;
                /* 0x0B0 */ short unk_B0;
            } kid;
            struct {
                /* 0x0A8 */ short move_ticks;
                /* 0x0AA */ short animation_timer;
                /* 0x0AC */ struct ObjectNodeHeader *effect;
                /* 0x0B0 */ short unk_B0;
            } griffon;
            struct {
                /* 0x0A8 */ short tile_x;
                /* 0x0AA */ short tile_y;
                /* 0x0AC */ union ActorScratchAC action;
                /* 0x0B0 */ struct ObjectNodeHeader *child;
            } golem;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ signed char shake_step;
                /* 0x0AB */ signed char script_index;
                /* 0x0AC */ unsigned char pose;
                /* 0x0AD */ unsigned char pending_actions; /* removed from the global count on transition */
                /* 0x0AE */ unsigned char action_delay;
                /* 0x0AF */ unsigned char script_active;
                /* 0x0B0 */ unsigned char state;
                /* 0x0B1 */ unsigned char step;
            } beldo_large;
            struct {
                unsigned char pad_A8[8];
                /* 0x0B0 */ unsigned short boss_active;
                /* 0x0B2 */ short script_active;
            } ghosh_boss;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ short script_index;
                /* 0x0AE */ unsigned short relink_enabled;
                /* 0x0B0 */ unsigned char state;
                /* 0x0B1 */ unsigned char countdown;
                /* 0x0B2 */ unsigned char script_active;
                /* 0x0B3 */ unsigned char phase;
                /* 0x0B4 */ union ActorScratchB4 progress;
            } ghosh;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ union ActorScratchAC color;
                /* 0x0B0 */ short saved_facing;
                /* 0x0B2 */ short unk_B2;
                /* 0x0B4 */ short unk_B4;
                /* 0x0B6 */ short cycles_left;
                /* 0x0B8 */ short fade_complete;
            } damage;
            struct {
                /* 0x0A8 */ short saved_height;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ struct ObjectNodeHeader *effect;
            } block;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ struct ObjectNodeHeader *effect;
            } clown;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ struct ObjectNodeHeader *parent;
            } ghosh_child;
            struct {
                unsigned char pad_A8[16];
                /* 0x0B8 */ short script_index; /* selects rise or descent in the motion callback */
                /* 0x0BA */ unsigned char script_active;
                /* 0x0BB */ unsigned char script_queued;
            } beldo;
            struct {
                /* 0x0A8 */ struct SentinelSpriteNode *effect; /* item-use effect, kept at the actor until its animation ends */
                /* 0x0AC */ unsigned char saved_luck;
            } killer;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ unsigned char mode;
                /* 0x0AD */ signed char action_marker;
            } glacier;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ short launch_height;
            } picket;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ unsigned short saved_clut;
            } saber;
            struct {
                /* 0x0A8 */ short timer;
                /* 0x0AA */ short animation_timer;
            } grineut;
            struct {
                /* 0x0A8 */ short particle_ticks;
                /* 0x0AA */ short saved_facing;
            } naplass;
            struct {
                /* 0x0A8 */ short scatter_radius;
            } ifrit;
            struct {
                /* 0x0A8 */ short phase;
                /* 0x0AA */ short saved_facing;
                /* 0x0AC */ short angle;
                /* 0x0AE */ short palette;
            } mandara;
            struct {
                /* 0x0A8 */ short timer;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ union ActorScratchAC action;
            } manoeva;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short travel_steps;
                /* 0x0AC */ short unk_AC;
                /* 0x0AE */ short flash_radius;
            } troll;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short element;
                /* 0x0AC */ short wobble;
                /* 0x0AE */ short duration;
            } tyrant;
            struct {
                /* 0x0A8 */ short bob_frame;
            } univern;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ union ActorScratchAC height_offset;
            } kraken;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short timer;
                /* 0x0AC */ union ActorScratchAC motion;
                /* 0x0B0 */ int unk_B0;
                /* 0x0B4 */ short saved_ground_height;
                /* 0x0B6 */ short height;
            } baloon;
        } scratch;
    } tail;
} ActorRecord;                                    /* 0xBC: the pooled actor body */

/* PlayerRecord: the dungeon player's body, 0x12C bytes after its static node header (initialize_dungeon_actor
 * clears 0x53 words = 0x14C and points the node's position/sprite slots at the external D_80083780 / D_80082E80).
 * The first 0xBC bytes are the player's ActorRecord; the tail is player-only and never exists in a pooled actor.
 * D_800814A8 / D_800E3D7C are typed as the ActorRecord they point at (almost every use is actor-generic); a
 * player-only callback can take PlayerRecord when its installer guarantees the tail. */
/* Player body in the static scene node; initialize_dungeon_actor clears and reuses it on setup.
 * The tail after ActorRecord is player-only and must not be read from pooled monster/familiar bodies. */
struct SpritePartCommand;

typedef struct PlayerRecord {
    /* 0x000 */ ActorRecord actor; /* shared player statistics and action state; occupies the first 0xBC bytes */
    /* 0x0BC */ struct DungeonItemEntry *held_item; /* item the player holds for the current action: begin_holding_item and the egg and menu target paths store it; the pickup animation renders it and tests its kind, the targeted action reads its slot number */
    /* 0x0C0 */ struct DungeonItemEntry *saved_summoning_item; /* retained across the creature-save animation */
    unsigned char pad_C4[4];
    /* 0x0C8 */ void * wait_object; /* borrowed menu/selection/transition node; waiters test its header flag 0x8000, then clear this pointer */
    /* 0x0CC */ unsigned char *action_frames;
    /* 0x0D0 */ struct DungeonItemEntry *familiar_items[2]; /* the inventory entry bound to each deployed familiar, parallel to the first two familiar actor slots the player keeps at +0xAC (actor.tail.player.familiars[slot]): the floor restore stores &GAME_STATE->items[n] from the saved familiar item indexes, recall reads the familiar record index from the low five bits of the entry's flags byte, clears bit 0x20 there and clears the slot. */
    /* 0x0D8 */ DungeonItemEntry *additional_display_item;
    /* 0x0DC */ int unk_DC[2]; /* initialize_dungeon_actor stores the player's object colour in both words */
    /* 0x0E4 */ void *menu_alternate[2]; /* menu cache alternate familiar slots */
    /* 0x0EC */ unsigned char pad_EC[4];
    /* 0x0F0 */ DungeonItemEntry *selected_floor_entry; /* selected four-byte floor/map item entry, or null */
    /* 0x0F4 */ struct SpritePartCommand *trail_sprite_source;                       /* player transition data */
    /* 0x0F8 */ unsigned short luck_phase; /* advanced once per player turn; the turn update sets luck from rsin(luck_phase) (a smaller swing around a lower base while cursed); carried across floors in GAME_STATE->carry.player_F8 */
    /* 0x0FA */ unsigned char familiar_slot_state[2]; /* the blue collar unlocks slot one, deployment checks the slot state */
    /* 0x0FC */ int dungeon_money; /* gold collected during this dungeon visit */
    /* 0x100 */ short trap_index; /* signed: the destination-move handlers start the trap trigger when it is zero or more */
    /* 0x102 */ unsigned char special_attack;            /* player transition flag */
    /* 0x103 */ unsigned char pad_103[1];
    /* 0x104 */ ActorRecord *selected_familiar; /* selected familiar actor address during command selection; cleared when player input starts a new selection */
    /* 0x108 */ DungeonItemEntry shown_item; /* item entry the eating action and the item-use display point their held-item attachment at */
    /* 0x10C */ unsigned short damage_reaction_flags;           /* completion/status bits of the timed sequence */
    /* 0x10E */ short action_frame_index;
    /* 0x110 */ struct DungeonItemEntry *pending_item_action; /* item whose use is deferred until the player's action runs; stored only when the owner is the player */
    /* 0x114 */ int upgrade_effect_color;                      /* word stores 0x202080 / 0x802020 before item-effect dispatch */
    /* 0x118 */ unsigned short floor_turns; /* player turns taken on this floor: floor setup clears it, the turn update adds one per turn unless the log flag 8 is set; set_monster_reachability_flag compares it with 0x401 */
    /* 0x11A */ short saved_facing; /* restored when the player returns to its tile after the target-facing hop */
    /* 0x11C */ struct ActorRecord *message_actor; /* actor a pending player message names: the lift path stores an actor it cannot lift and update_lift_object prints its name; begin_actor_spell_action stores the casting actor */
    /* 0x120 */ short familiar_command_from_menu;
    unsigned char pad_122[2];
    /* 0x124 */ ActorRecord *unk_124; /* actor the player lifts, carries, pushes or throws, or null; the lift lookup can also leave a dropped-item body or a failure sentinel here */
    /* 0x128 */ int turn_random;
} PlayerRecord;                                   /* 0x12C */

#endif

