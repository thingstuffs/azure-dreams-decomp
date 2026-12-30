#ifndef SHARED_ENTITY_H
#define SHARED_ENTITY_H

/* FamiliarRecord.movement_queue_state */
#define PATH_CHOICE_OPEN 0x80 /* the actor has not chosen its move for this turn */
#define PATH_LENGTH_MASK 0x7F /* number of tiles queued in path_x and path_y; `&= PATH_LENGTH_MASK` closes the choice */

/* ActorRecord.action_work.player.input_flags. The upper four bits hold the last diagonal of the direction pad, while triangle is held. */
enum PlayerInputFlags {
    PLAYER_LANDING_DUE = 0x1, /* in the air: the landing frames follow */
    PLAYER_ON_GROUND = 0x10,
    PLAYER_CROSS_HELD = 0x40, /* the cross button must be let go before it counts again */
    PLAYER_PICKUP_DUE = 0x80, /* an item was picked up; its animation follows */
    PLAYER_WAKE_DUE = 0x100, /* the monsters nearby will be woken */
    PLAYER_ON_MENU_TILE = 0x200, /* the tile opens a menu, as an elevator does */
    PLAYER_TURNING = 0x400, /* still turning, one step a frame, toward the direction pressed; walks after it */
    PLAYER_AIRBORNE = 0x800, /* was above the ground in the last frame */
};

/* ActorRecord.action_state_flags. The bits from 0x1000 up differ from species to species; its header names them. Bit 0x1 also has other
 * uses: hop frames shown (turns_movement_and_floor_contact.c), attack running (Manoeva). */
enum ActionStateFlags {
    ACTION_ABILITY_ALLOWED = 0x1, /* this turn's roll lets the actor use an ability */
    ACTION_FACING_ROUNDED_UP = 0x2, /* the target's direction is a little below the facing chosen: detours turn to the lower side first */
    ACTION_NO_LANDING = 0x4, /* the actor passes through the ground */
    ACTION_NO_GRAVITY = 0x8, /* height speed is not increased by falling */
    ACTION_ABILITY_WAS_ALLOWED = 0x10, /* an earlier roll allowed an ability, used or not: outside the party the next ones succeed 16 times less often */
    ACTION_SPELL_RELEASED = 0x80, /* the caster lets the waiting spell effect start */
    ACTION_ROLL_WON = 0x100, /* this turn's one-in-n ability roll succeeded */
    ACTION_WAS_OFFSCREEN = 0x400, /* the frame for the present facing is chosen when the sprite comes into view */
};

/* FamiliarRecord.town_monster_slot of a monster that has no entry in GAME_STATE->town_monsters.
 * advance_actor_removal has a message of its own for TOWN_MONSTER_NONE and for TOWN_MONSTER_EGG_BOMB, and none for
 * the split body. */
enum TownMonsterSlotMark {
    TOWN_MONSTER_SPLIT_BODY = 0xFD, /* the second body of a Manoeva that split: it goes without a message */
    TOWN_MONSTER_EGG_BOMB = 0xFE,   /* hatched from an egg that was thrown as a bomb */
    TOWN_MONSTER_NONE = 0xFF        /* hatched or created in the tower */
};
/* FamiliarRecord.ai_mode: what the player told the familiar to do. The menu shows the modes from left to right in
 * this order, but counts them the other way (4 less ai_mode). */
enum FamiliarBehavior {
    FAMILIAR_USES_ALL = 0,       /* goes for enemies with spells and attacks; also every monster of the tower */
    FAMILIAR_ATTACKS = 1,        /* goes for enemies with direct attacks only; may still cast its spell of effect 0x1E on a party member low on HP */
    FAMILIAR_SUPPORTS = 2,       /* follows the player and adds its magic to the player's attack */
    FAMILIAR_FOLLOWS = 3,
    FAMILIAR_STANDS = 4          /* keeps its place, and fights only an enemy beside it */
};
#define PLAYER_ATTACK_JOINED 0x1000 /* player only: an ally acts together with this attack */
#define PLAYER_ATTACK_JOINABLE 0x2000 /* player only: the attack has begun and has not struck yet */

#define MP_POINTS(n) ((n) * 0x100) /* n MP, in the 1/256 MP of FamiliarRecord.mp_fraction and mp together */

#define MP_PER_STEP_OR_WAIT 4 /* 1/64 MP: the usual cost of a step or of waiting; some species pay another, attacks and spells have their own */

/* FamiliarRecord.accuracy: an attack adds four times its luck roll and hits at 0x80 or more; against the player with shield 2 a
 * quarter is taken off the sum. A helpless target is not missed this way, but its own luck roll can dodge the blow. */
#define ACCURACY_NORMAL 0x7C /* without that shield it misses only when the luck roll is 0 */
#define ACCURACY_FULL 0x80 /* without that shield it needs no luck roll */

#define ATTACK_HEIGHT_REACH 64 /* an attack finds a target whose height differs by less than this; most attack checks let the limit itself pass, those of Nyuel and Volcano do not */

#define SPELL_CAST_SCAN_TILES 16 /* tiles ahead in which a caster first looks for a target; the range of the spell itself is SpellDefinition.range */

/* ActorRecord.height_offset of most species with ACTOR_HOVERING, in world units; up is negative. The height is left alone
 * from HOVER_HEIGHT - HOVER_BAND to HOVER_HEIGHT and brought back by HOVER_STEP outside. Kid and Kraken add the terrain
 * under them. Garuda, Cyclone, Flame, Zu and Univern have a band of their own; after a fast turn some of them are set to
 * HOVER_HEIGHT too. */
#define HOVER_HEIGHT (-32)
#define HOVER_BAND 8
#define HOVER_STEP 8 /* per call of the routine that runs once a frame */

#define FALL_SPEED_PER_TICK 0x14000 /* fall speed added per frame and tick in the air: 1.25 world units, in 1/65536 */

#include "dungeon/player/familiar_record_entry.h"
#include "shared/actor_status.h"
#include "sdk/libgte_matrix.h"
#include "shared/dungeon_item_entries.h" /* DungeonItemEntry (FamiliarRecord.carried_item) */
#include "shared/sprite_frame_state.h" /* SpriteColor */

struct DungeonItemEntry;

/* Object-system records of the DUNGEON and TOWN object pools. An object is a 0x20-byte ObjectNodeHeader
 * (shared/object_node.h) followed by a body that depends on its callback; the node's +0x08 and +0x0C slots
 * point at separate position (ObjectPosition) and sprite (SpriteFrameState) records. The records the game
 * allocates are ObjectPosition (0x18), ActorRecord (0xBC, the pooled actor body) and PlayerRecord (0x12C, the
 * static player body, which is ActorRecord plus a player tail). */

/* One position component stored as a 16.16 word; position initializers and motion updates write it. */
/* UNION: update_snowball_minigame_actor advances the whole position word through add_motion_deltas_to_position and
 * compares its signed integer half with the ground height; its position is the one that run_active_node_callbacks
 * passes for the node made by create_snowball_minigame. This covers both members. Where a read needs the unsigned
 * integer half, it uses a value cast. */
typedef union Fixed1616 {
    int v; /* complete signed 16.16 value */
    struct {
        unsigned short frac; /* low 16 fractional bits */
        short i; /* signed integer part, read by terrain and tile queries */
    } w;   /* w.i: the integer half, read as a signed halfword */
} Fixed1616;
#define WORLD_UNITS(n) ((n) * 0x10000) /* n world units as the word of a Fixed1616; a tile is 64 units wide */

/* ObjectPosition: the 0x18-byte position and motion record that an object node points at through
 * ObjectNodeHeader.position. Node allocation places it at node+0xDC, +0xE8, +0xF4 or
 * +0x10C according to the flags (payload - 0x18). The static player and town scene nodes point it at
 * view_reference_entity, which spawn_dungeon_player_and_init_camera clears with six words. add_motion_deltas_to_position adds each
 * velocity word to the matching coordinate. */
/* World position and motion owned through ObjectNodeHeader.position.
 * Pooled storage lasts until node retirement; scene setup clears the separate static player position.
 * The nodes of lines, rays, trails and segments do not move by the velocity: they keep the other end of the line there.
 * The falling streaks of the town map hold one in their body, for the head of the streak. */
typedef struct ObjectPosition {
    /* 0x00 */ Fixed1616 x; /* world X, signed 16.16; tile centers are tile * 64 + 32 */
    /* 0x04 */ Fixed1616 y; /* world Y on the ground plane, signed 16.16 */
    /* 0x08 */ Fixed1616 z; /* world height, signed 16.16; integer half is used for terrain queries */
    /* Effects also keep other things in the velocity words: a destination, or the fixed center that they turn about;
     * thrown items the tile column, the tile row and the floor height of the landing, in the high halves; Beldo and the
     * Hikewne egg in velocity_z the height where the descent ends; shaded rings the red, green and blue phase, in the
     * high halves; the score objects of the gym in velocity_y the acceleration of z. */
    /* 0x0C */ Fixed1616 velocity_x; /* X increment per motion update, in the same 16.16 units as x */
    /* 0x10 */ Fixed1616 velocity_y; /* Y increment per motion update, in the same 16.16 units as y */
    /* 0x14 */ Fixed1616 velocity_z; /* height increment per motion update, in the same 16.16 units as z */
} ObjectPosition;                                  /* 0x18 */

/* ActorRecord: the body of a live actor (monster, familiar or the player), the 0xBC bytes after a 0x20-byte
 * ObjectNodeHeader in a pooled 0x124-byte node allocated with flags 0x112. reset_node_pool steps by 0x124,
 * and alloc_list_node puts the ObjectPosition at node+0xDC and the SpriteFrameState at node+0xF4, so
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
 * alloc_list_node owns pooled bodies; init_monster_from_stats seeds monster template bytes. */
typedef struct ActorRecord {
    /* 0x000 */ FamiliarRecord creature; /* the part that a familiar's saved record and every actor share; the player's actor has it too */
    /* UNION: update_salaman_motion_and_facing calls the handler of any actor with the actor's own record. The player's
     * control routines take the whole PlayerRecord that this record begins: update_player_and_actor_turns installs and
     * compares them through player_handler and then calls handler on the same actor, and finish_frog_status_action
     * installs one too. They read members past this record, so one pointer type for both would need a cast in each. */
    /* 0x08C */ union {
        ActorActionHandler handler; /* called with body, position, sprite and the same body */
        PlayerActionHandler player_handler; /* the player's control routines */
    } action_callback; /* the routine run each frame for the current action */
    /* UNION: update_wall_of_ice adds the fall speed to the whole 16.16 word of its actor (value) and, when
     * the actor meets the ground, stores the integer half alone (parts.high) on the same actor. A store into
     * half of the word has no plain spelling. The layout is that of Fixed1616. */
    /* 0x090 */ union {
        int value;
        struct {
            unsigned short low;
            short high;
        } parts;
    } height_offset; /* offset from ground_height, negative above the ground: gravity and movement add velocity_z to
                      * the word and its high half to ground_height for motion z; the high half is signed (unsigned
                      * reads take value casts) */
    /* 0x094 */ short sprite_direction; /* the sprite direction frame shown, ((view angle + facing + 0x100) >> 9) & 7; the frame is reselected when it changes */
    /* 0x096 */ short action_timer; /* counts the ticks of the current action down; timed movement uses -1 to wait
                                     * for animation flags and zero when the wait ends */
    /* 0x098 */ unsigned short action_state_flags;
    /* 0x09A */ unsigned char action_id; /* action-table selector */
    /* 0x09B */ unsigned char action_phase; /* phase within the selected action */
    /* 0x09C */ signed char route_room; /* room index of the exit the actor routes toward; select_actor_route_target keeps the target while the sprite's room matches it */
    /* 0x09D */ signed char fall_ticks; /* ticks spent airborne: the gravity update adds it times 0x14000 to the fall speed, increments it while airborne and clears it on contact */
    /* 0x09E */ short action_count; /* a count of the current action: ticks of a bob, frames left in a move, number of child nodes.
                                      * The player keeps the view direction, 0 to 7, for resolve_player_input_facing */
    /* UNION: update_kewne_ellipse_attack reads and writes the high half and updates the whole word
     * of the one body it is called with.
     * Other actions keep a child node here. Maximum and Naplass retain a SentinelSpriteNode,
     * while Cyclone keeps the node returned by create_directional_render_object. */
    /* 0x0A0 */ union {
        int height; /* 16.16 height added to height_offset or taken from it */
        struct {
            short ticks;
            short high;
        } parts; /* ticks: wait or bob step; high: whole units of height */
        struct {
            short pad;
            short input_flags;
        } player; /* the player only: flags of the input handlers */
        void *effect_node; /* borrowed until the action releases its child */
    } action_work; /* work word of the current action */
    /* UNION: update_sleeping_death reads the high half of its body (halves.high), copies the whole
     * word (height) and then clears the high half alone, all on the one body it is called with;
     * select_creature_action_and_target reads the high half of a Stealth and the top byte (bytes[3]) of a Pulunpa.
     * The species and the running action decide the member: hops keep a height, timers, counts and other small
     * values use the halves, Dragon, Flame, Ghosh, Kid, Kraken, Manoeva, Nyuel, Univern and Volcano keep nodes, and the actor made by
     * spawn_salaman keeps its frame table. */
    /* 0x0A4 */ union {
        int height; /* 16.16 height added to height_offset or taken from it; landing adds the fall up here */
        ActorScratchHalves halves; /* high: 1 while a Stealth is vanished */
        unsigned char bytes[4];
        struct SpriteSourceEntry **frames; /* the frame table of the tile actor, one entry for each direction */
        struct ObjectNodeHeader *nodes[1]; /* child nodes, indexed by the spawner's loop below action_count, which kid, univern and kraken set to 1; a Manoeva keeps the actor it turned into, its split bodies their parent. Flame keeps three, in this word and the two after it, and reads all three through this member */
    } action_data; /* second work word of the current action */
    /* UNION: spawn_dungeon_player_and_init_camera publishes the player and its first member.
     * Of 182 reviewed spell and familiar accesses, 103 have trace rows, all on the player
     * body. The other 79 follow player pointers in source. Pooled actors use these
     * five words as action scratch. */
    /* 0x0A8 */ union {
        struct {
            /* 0x0A8 */ unsigned char attack_spell_id; /* Set by spell effects and cleared after the attack. */
            /* 0x0A9 */ unsigned char attack_spell_variant; /* Scales the chance and the length of the blindness or
                                                             * paralysis that the attack spell causes. */
            /* 0x0AA */ unsigned char pad_AA[2];
            /* Deployment fills slots 0 and 1. The detach scan checks all four slots,
             * and handle_player_input selects a slot with a two-bit index. */
            /* 0x0AC */ struct ActorRecord *familiars[4];
        } player;
        /* UNION: The action handler selects the scratch layout. The movement and attack handlers of a given monster
         * share its body. For example, update_u_boat_submerge clears the phase and steps that update_u_boat_wall_following
         * reads, and the spot of the scouting U-Boat reads the phase and step through its owner. */
        union {
            struct {
                /* 0x0A8 */ short saved_species; /* species to restore when the frog status ends */
                unsigned char pad_AA[2];
                /* 0x0AC */ void (*saved_callback)(); /* update routine of the node before the change */
            } frog;
            struct {
                /* 0x0A8 */ short tile_x; /* the egg on the floor that a Viper has seen; no reader found */
                /* 0x0AA */ short tile_y;
            } viper_egg;
            struct {
                unsigned char pad_A8[2];
                /* 0x0AA */ short tile_x; /* the tile beside the player that move_actor_beside_player walks to */
                unsigned char pad_AC[2];
                /* 0x0AE */ short tile_y;
            } join_player;
            struct {
                /* 0x0A8 */ short unk_A8; /* cleared when the replacement starts; no reader found */
            } nyuel;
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
                /* 0x0AC */ short unk_AC; /* cleared when the replacement starts, as in snowman */
            } arachne;
            struct {
                /* 0x0A8 */ int velocity_step_x;
                /* 0x0AC */ int velocity_step_y;
                /* 0x0B0 */ short saved_facing;
                /* 0x0B2 */ short idle_turn_ticks;
            } kewne;
            struct {
                /* 0x0A8 */ int velocity_step_x;
                /* 0x0AC */ int velocity_step_y;
                /* 0x0B0 */ int event_flags; /* enum KewneExplanation */
                /* 0x0B4 */ short unk_B4;
                /* 0x0B6 */ short unk_B6;
                /* 0x0B8 */ unsigned char event_state; /* enum KewneTalkState */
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
                /* 0x0B4 */ Fixed1616 bob_offset; /* added to as a whole; its integer half is taken off the drawn height */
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
                /* 0x0AC */ SVECTOR attach_position; /* sprite attachment offset plus world position */
            } viper;
            struct {
                /* 0x0A8 */ short ticks;
                /* 0x0AA */ short unk_AA;
                /* 0x0AC */ struct ObjectNodeHeader *effect;
                /* 0x0B0 */ unsigned char state;
                /* 0x0B1 */ unsigned char step;
                /* 0x0B2 */ unsigned char substep;
                /* 0x0B3 */ unsigned char phase;
                /* 0x0B4 */ unsigned char mode; /* how it comes up, 0 to 2 (begin_u_boat_surface); in the search for a wall, before it follows one, the eighth turns tried */
                /* 0x0B5 */ unsigned char submerged; /* only the periscope is above the floor */
                /* 0x0B6 */ short saved_x;
                /* 0x0B8 */ short saved_y;
                /* 0x0BA */ short saved_ground_height;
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
                /* 0x0AC */ short punch_distance; /* tiles to the target of the charged punch */
                /* 0x0AE */ unsigned char charge_state; /* 0 not charged, 1 charged, 2 the charged punch has a target */
                /* 0x0AF */ unsigned char jumps_in_place; /* nobody ahead and the next tile cannot be entered: the jump attack does not move forward */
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
                /* 0x0B4 */ unsigned char mode; /* 1 while the death holds one pending action, until the end script starts; else 0 */
            } ghosh;
            struct { /* the U-Boat of the scene before the fight with Ghosh */
                unsigned char pad_A8[4];
                /* 0x0AC */ struct ObjectNodeHeader *effect; /* the node made by create_tracked_fade_sprite; no reader found */
                /* 0x0B0 */ unsigned char state; /* counts the effects of create_directional_child_effect; no reader found */
                unsigned char pad_B1[3];
                /* 0x0B4 */ short path_step;
                /* 0x0B6 */ signed char submerged; /* 1 from its creation until it has surfaced; only written */
            } scene_u_boat;
            struct {
                unsigned char pad_A8[4];
                /* 0x0AC */ SpriteColor color; /* eased toward red in the dive and back; the fire particles and the glow linked to the sprite take it, the fading copies the sprite's own colour */
                /* 0x0B0 */ short saved_facing;
                /* 0x0B2 */ unsigned short grow_ticks; /* ticks the sprite still stretches before it shrinks away */
                /* 0x0B4 */ short unk_B4;
                /* 0x0B6 */ short cycles_left; /* attacks and moves before it is defeated, 16 at the start */
                /* 0x0B8 */ short fade_complete;
            } salaman; /* the summoned creature made by spawn_salaman */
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
                /* 0x0A8 */ short scatter_height;
            } ifrit;
            struct {
                /* 0x0A8 */ short phase;
                /* 0x0AA */ short saved_facing;
                /* 0x0AC */ short part_clut_row;
                /* 0x0AE */ short palette;
            } mandara;
            struct {
                /* 0x0A8 */ short timer;
                /* 0x0AA */ short linked_child_count; /* creatures that split from it */
                /* 0x0AC */ unsigned char transform_mode; /* what it turns into: ManoevaTransformMode */
                /* 0x0AD */ unsigned char disguised; /* set on the Manoeva that looks like an item on the floor, cleared when it starts to fade out; the map draws it in the colour of floor items */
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
                /* 0x0AC */ Fixed1616 height_offset;
            } kraken;
            struct {
                /* 0x0A8 */ short unk_A8;
                /* 0x0AA */ short timer;
                /* 0x0AC */ Fixed1616 motion;
                /* 0x0B0 */ int unk_B0;
                /* 0x0B4 */ short saved_ground_height;
                /* 0x0B6 */ short height;
            } baloon;
        } scratch;
    } tail;
} ActorRecord;                                    /* 0xBC: the pooled actor body */

/* ActorRecord.tail.scratch.u_boat.mode selects a surface action or counts wall search turns. */
enum UBoatMode {
    U_BOAT_SURFACE_ONLY = 0, /* Spend the turn surfacing and clear the pending order when the rise finishes */
    U_BOAT_SURFACE_FOR_ORDER = 1, /* Surface before carrying out the pending attack or ability */
    U_BOAT_SURFACE_FOR_COMBINED = 2, /* Reserve a pending action while surfacing for a joint attack */
    /* After this many eighth turns, drive on the next cardinal heading instead of scanning */
    U_BOAT_SCAN_TURN_LIMIT = 7,
};

/* ActorRecord.tail.scratch.golem.charge_state tracks readiness and target selection. */
enum GolemChargeState {
    GOLEM_PUNCH_UNCHARGED = 0, /* Resume ordinary actions after spending or cancelling the charge */
    GOLEM_PUNCH_CHARGED = 1, /* Charged, without a target */
    GOLEM_PUNCH_TARGET_LOCKED = 2, /* Charged, with a target */
};

/* ActorRecord.tail.scratch.glacier.mode signals ice removal to Glacier. */
enum GlacierIceStatus {
    GLACIER_ICE_PENDING = 0, /* Clear the completion mark before blowing cold particles */
    GLACIER_ICE_REMOVED = 0x4D, /* Signal that the broken ice is gone so Glacier can finish */
};

/* ActorRecord.tail.scratch.ghosh.phase selects the idle pose after recoil or movement. */
enum GhoshStance {
    GHOSH_INITIAL_STANCE = 0, /* Select the original Ghosh idle frames */
    GHOSH_POST_SCENE_STANCE = 1, /* Use the new idle frames after the scene ends */
};

/* ActorRecord.tail.scratch.ghosh.mode tracks the pending action held for the end script. */
enum GhoshEndMode {
    GHOSH_END_NOT_PENDING = 0, /* Allow normal defeat handling while no end action is reserved */
    GHOSH_END_PENDING = 1, /* Hold one pending action until the end script can start */
};

/* ActorRecord.tail.scratch.beldo_large.state controls speed and the return to the first form. */
enum BeldoEncounterStage {
    BELDO_STAGE_OPENING = 0, /* Use the shorter walk timer before the scripted speed boost */
    BELDO_SPEED_UP = 1, /* Keep the speed status active and count pending moves during turn selection */
    /* End the speed boost and turn toward the player before restoring the first form */
    BELDO_STAGE_RETURN_TO_FIRST = 2,
};

/* ActorRecord.action_timer can wait for animation or count down a fixed recoil delay. */
enum RecoilWait {
    RECOIL_WAIT_FOR_ANIMATION = -1, /* Wait until the sprite animation finishes before ending this recoil phase */
    RECOIL_WAIT_DONE = 0, /* No fixed delay is left */
    RECOIL_DRAGON_TICKS = 5, /* Use a short timed slide for Dragon when it can act normally */
    RECOIL_PICKET_TICKS = 6, /* Use the normal Picket slide duration while it can act freely */
    ACTOR_RECOIL_FALLBACK_TICKS = 8, /* Use a fixed wait when the actor is asleep, paralyzed or out of MP */
};

/* ActorRecord.tail.scratch.u_boat.submerged selects the surfaced or periscope state. */
enum UBoatDepth {
    U_BOAT_SURFACED = 0, /* At the surface */
    U_BOAT_SUBMERGED = 1, /* Leave only the periscope visible and exclude the actor from the target check */
};

/* PlayerRecord: the body of the dungeon player, 0x12C bytes after its static node header. spawn_dungeon_player_and_init_camera
 * clears 0x53 words and gives the node view_reference_entity as position and reference_tile_object as sprite. The first
 * 0xBC bytes are the player's ActorRecord; the tail is player-only and never exists in a pooled actor.
 * dungeon_player_actor points at the player and primary_actor_record at its first member.
 * Player-only callbacks may use the tail when their installer guarantees it. */
/* Player body in the static scene node; spawn_dungeon_player_and_init_camera clears and reuses it on setup.
 * The tail after ActorRecord is player-only and must not be read from pooled monster/familiar bodies. */
struct SpritePartCommand;

#define PLAYER_DAMAGE_REACTION_DUE 1 /* PlayerRecord.damage_reaction_flags: a hit was taken; the next update starts the reaction */

typedef struct PlayerRecord {
    /* 0x000 */ ActorRecord actor; /* shared player statistics and action state; occupies the first 0xBC bytes */
    /* 0x0BC */ struct DungeonItemEntry *action_item; /* item the player holds for the current action: begin_holding_item and the egg and menu target paths store it; the pickup animation renders it and tests its kind, the targeted action reads its slot number */
    /* 0x0C0 */ struct DungeonItemEntry *saved_summoning_item; /* retained across the creature-save animation */
    unsigned char pad_C4[4];
    /* 0x0C8 */ struct ObjectNodeHeader *wait_object; /* the menu, selection or transition node waited for: when it has NODE_REMOVE the waiter goes on and clears this pointer */
    /* 0x0CC */ unsigned char *action_frames;
    /* 0x0D0 */ struct DungeonItemEntry *familiar_items[2]; /* the inventory entry bound to each deployed familiar, parallel to the first two familiar actor slots the player keeps at +0xAC (actor.tail.player.familiars[slot]): the floor restore stores &GAME_STATE->items[n] from the saved familiar item indexes, recall reads the familiar record index from the low five bits of the entry's flags byte, clears bit 0x20 there and clears the slot. */
    /* 0x0D8 */ DungeonItemEntry *additional_display_item;
    /* 0x0DC */ int unk_DC[2]; /* spawn_dungeon_player_and_init_camera stores the player's object colour in both words */
    /* 0x0E4 */ void *replaced_familiars[2]; /* for each familiar slot, the familiar that a stand-in replaced there;
                                              * the menu still finds it by that slot */
    /* 0x0EC */ unsigned char pad_EC[4];
    /* 0x0F0 */ DungeonItemEntry *selected_floor_entry; /* selected four-byte floor/map item entry, or null */
    /* 0x0F4 */ struct SpritePartCommand *trail_sprite_source;                       /* player transition data */
    /* 0x0F8 */ unsigned short luck_phase; /* advanced once per player turn; the turn update sets luck from rsin(luck_phase) (a smaller swing around a lower base while cursed); carried across floors in GAME_STATE->carry.luck_phase */
    /* 0x0FA */ unsigned char familiar_slot_state[2]; /* the blue collar unlocks slot one, deployment checks the slot state */
    /* 0x0FC */ int dungeon_money; /* gold collected during this dungeon visit */
    /* 0x100 */ short trap_index; /* signed: the destination-move handlers start the trap trigger when it is zero or more */
    /* 0x102 */ unsigned char special_attack;            /* player transition flag */
    /* 0x103 */ unsigned char pad_103[1];
    /* 0x104 */ ActorRecord *selected_familiar; /* selected familiar actor address during command selection; cleared when player input starts a new selection */
    /* 0x108 */ DungeonItemEntry shown_item; /* item entry the eating action and the item-use display point their held-item attachment at */
    /* 0x10C */ unsigned short damage_reaction_flags;           /* PLAYER_DAMAGE_REACTION_DUE */
    /* 0x10E */ short action_frame_index;
    /* 0x110 */ struct DungeonItemEntry *pending_item_action; /* item whose use is deferred until the player's action runs; stored only when the owner is the player */
    /* 0x114 */ int upgrade_effect_color;                      /* word stores 0x202080 / 0x802020 before item-effect dispatch */
    /* 0x118 */ unsigned short floor_turns; /* player turns taken on this floor: floor setup clears it, the turn update adds one per turn unless the log flag 8 is set; check_floor_collapse_limits acts only once it is above 0x400 or the log holds more than 0xC00 entries */
    /* 0x11A */ short saved_facing; /* restored when the player returns to its tile after the target-facing hop */
    /* 0x11C */ struct ActorRecord *message_actor; /* actor a pending player message names: the lift path stores an actor it cannot lift and update_lift_object prints its name; begin_actor_spell_action stores the casting actor */
    /* 0x120 */ short familiar_command_from_menu;
    unsigned char pad_122[2];
    /* 0x124 */ ActorRecord *carried_or_pushed_object; /* what the player lifts, carries, pushes or throws, or null: an actor, a dropped item body or a node */
    /* 0x128 */ int turn_random;
} PlayerRecord;                                   /* 0x12C */

/* PlayerRecord.familiar_slot_state controls access to each collar. */
enum CollarState {
    COLLAR_LOCKED = 0, /* The player lacks this collar and cannot use its slot */
    COLLAR_AVAILABLE = 1, /* The collar is usable for familiar deployment */
    COLLAR_HELD_BY_PULUNPA = 2, /* Pulunpa holds the collar and the player cannot call out the familiar */
};

/* PlayerRecord.special_attack determines whether the attack animation deals its normal hit. */
enum PlayerAttackMode {
    PLAYER_ATTACK_NORMAL = 0, /* Deal the usual strike damage in either human or frog form */
    PLAYER_ATTACK_SKIP_NORMAL = 1, /* The spell handles the hit so the attack animation skips its normal strike */
};

/* Collar indices shared by the player's familiar slots and the corresponding saved arrays. */
enum CollarSlot {
    COLLAR_SLOT_RED = 0, /* The first collar, which the player has from the start */
    COLLAR_SLOT_BLUE = 1, /* The second collar becomes available when the player picks up the Blue Collar */
};

/* Word count for clearing an ObjectPosition. */
#define OBJECT_POSITION_WORDS 6 /* Zero the reference position and its three velocity components */

/* Special values of ActorRecord.route_room outside the room index range. */
enum RouteRoom {
    ROUTE_ROOM_PLAYER = -2, /* Initialize the player route cache when the floor is set up */
    ROUTE_ROOM_NONE = -1, /* Start without a cached exit room or forget it on losing sight of the player */
};

/* The script_active fields of the Ghosh and Selfi records indicate a running command stream. */
enum GhoshScriptActivity {
    GHOSH_SCRIPT_INACTIVE = 0, /* Signal that the script has stopped so the encounter can proceed */
    GHOSH_SCRIPT_ACTIVE = 1, /* Mark a newly selected script as running */
};

/* Stealth stores its visibility in ActorRecord.action_data.halves.high. */
enum StealthVisibility {
    STEALTH_VISIBLE = 0, /* Draw Stealth, including while it fades back into view */
    STEALTH_HIDDEN = 1, /* Keep Stealth unseen until the floor reveals monsters */
};

/* Stealth uses ActorRecord.action_data.halves.low as its reveal frame counter. */
enum StealthRevealFrame {
    STEALTH_REVEAL_INACTIVE = -1, /* Do not advance the fade until a hidden Stealth is revealed */
    STEALTH_REVEAL_START = 0, /* First frame of the reveal, which brightens the sprite from black */
    STEALTH_REVEAL_LAST = 9, /* Restore normal color and palette and stop the reveal counter */
};

/* Weadog stores its projectile marker in ActorRecord.action_data.halves.low. */
enum WeadogThrowMark {
    WEADOG_THROW_COMPLETE = 0, /* Allow the owner to spend MP and finish the throw */
    WEADOG_THROW_IN_FLIGHT = 0x4D, /* Keep the owner waiting while the meat is still in flight */
};

#endif
