#ifndef SHARED_AUDIO_COMMANDS_H
#define SHARED_AUDIO_COMMANDS_H

/* Packed low-16-bit SD_Call queue commands; drain_audio_commands_and_service_channels dispatches by bits 8..11.
 * The 0x300 group controls CD cues and bits 12..15 select its control mode; these are not sample-bank indices. */
enum AudioCommand {
    AUDIO_CURSOR_MOVE = 0x502, /* menu cursor moves one step */
    AUDIO_MENU_CONFIRM = 0x503, /* menu choice confirmed */
    AUDIO_CURSOR_SLIDE = 0x507, /* menu cursor slides toward its target index */
    AUDIO_ACCEPT = 0x514, /* choice accepted */
    AUDIO_CANCEL = 0x515, /* menu cancelled or closed */
    AUDIO_SLOT_REEL_STOP = 0x522, /* slot machine: a reel is stopped */
    AUDIO_SLOT_SPIN = 0x524, /* slot machine: reels spinning, requested every frame */
    AUDIO_SLOT_START = 0x526, /* slot machine: spin started */
    /* 0x500 to 0x5FF are the same in the town and in the dungeon. */
    AUDIO_PANEL_TURN = 0x504, /* a menu panel that turns over passes the edge; also the turning choice list */
    AUDIO_REFUSED = 0x506, /* a choice is not possible, an item does nothing or a load is too heavy; also a miss in two games */
    AUDIO_JUMP = 0x50A, /* the player leaves the ground */
    AUDIO_PUT_DOWN = 0x50C, /* an item or a carried object is set down or thrown out */
    AUDIO_SLEEP_BREATH_1 = 0x50E, /* the sleeping player, one after the other every 32 ticks */
    AUDIO_SLEEP_BREATH_2 = 0x50F,
    AUDIO_THROW = 0x512, /* something is thrown */
    AUDIO_COINS = 0x516, /* money is taken; also the sample for the volume of the effects */
    AUDIO_SPLASH = 0x517, /* something drops onto a tile that only floating monsters cross */
    AUDIO_FALL_ASLEEP = 0x520, /* an actor is put to sleep */
    AUDIO_PLACE_BET = 0x523, /* the counter of the bet comes up, slot machine and betting game */
    AUDIO_PICK_UP = 0x511, /* something is lifted or taken in hand */
    /* From 0x600 on the town has other sounds under the same numbers; these are the ones of the dungeon. */
    AUDIO_IMPACT_1 = 0x601, /* an attack or a spell hits; apply_attack_power_and_element_effects chooses between the two */
    AUDIO_IMPACT_2 = 0x602, /* also when the monsters of a den drop onto the floor */
    AUDIO_SWING_WEAPON = 0x605, /* the player attacks with a weapon, Saber cuts */
    AUDIO_SWING_FIST = 0x606, /* the player attacks without a weapon, Snowman breaks an obstacle */
    AUDIO_TROLL_SHOOT = 0x60C,
    AUDIO_CONFUSED = 0x611, /* an actor is confused */
    AUDIO_STATUS_GIVEN = 0x612, /* an actor is paralysed or blinded, or drains more magic; also the falling trap */
    AUDIO_FROG = 0x613, /* an actor is turned into a frog */
    AUDIO_HARM = 0x615, /* an actor loses attack, defence, speed or a level, or gets a bad status */
    AUDIO_SPELL_CAST = 0x703, /* a monster lets its spell go */
    AUDIO_FAMILIAR_MAGIC = 0x704, /* a familiar hatches, is called out or goes back */
    AUDIO_TELEPORT = 0x705, /* an actor vanishes to another place or comes out there */
    AUDIO_CURSE = 0x70A, /* a cursed item shows itself; also the trap that binds magic */
    AUDIO_MONSTER_STRIKE_1 = 0x808, /* the blow of a monster's attack, three kinds */
    AUDIO_MONSTER_STRIKE_2 = 0x804,
    AUDIO_MONSTER_STRIKE_3 = 0x809,
    AUDIO_MONSTER_LUNGE = 0x80E, /* a monster darts at its target */
    AUDIO_DIVE = 0x800, /* U-Boat goes under the floor and comes up; Ghosh too */
    AUDIO_SURFACE = 0x801,
    AUDIO_DEFEAT = 0x805, /* a defeated monster fades away */
    AUDIO_DEFEAT_2 = 0x806, /* the same for Ifrit and Manoeva */
    AUDIO_NOISE_ATTACK = 0x810,
    AUDIO_STEALTH_VANISH = 0x811,
    AUDIO_DREAMIN_HYPNOSIS = 0x812,
    AUDIO_VIEW_SHAKE = 0x818, /* the ground shakes */
    AUDIO_STOP_SEQUENCE = 0x71, /* 0x70 group, one bit for each kind of sound: 1 the music sequence */
    AUDIO_STOP_EFFECTS = 0x72, /* 2 the voices of sound effects */
    AUDIO_STOP_CD = 0x74, /* 4 the CD stream */
    AUDIO_STOP_ALL = 0x7F,
    AUDIO_PAUSE_SEQUENCE = 0xE1, /* 0xE0 group, the same bits */
    AUDIO_PAUSE_STREAM = 0xE4,
    AUDIO_RESUME_SEQUENCE = 0xF1, /* 0xF0 group, the same bits */
    AUDIO_RESUME_STREAM = 0xF4, /* the paused stream goes on where it stopped */
    AUDIO_FADE_SEQUENCE_FAST = 0xB1, /* fades the music sequence out, 15 a step */
    AUDIO_FADE_SEQUENCE = 0xC1, /* 4 a step */
    AUDIO_FADE_SEQUENCE_SLOW = 0xD1, /* 2 a step */
    AUDIO_FADE_ALL_FAST = 0xBF, /* the same for the sequence and the stream; the voices of effects do not fade */
    AUDIO_FADE_ALL = 0xCF,
    AUDIO_PLAY_SEQUENCE = 0x200, /* starts the music sequence of the loaded bank whose number is in the low byte, here the first */
    AUDIO_LEVEL_UP = 0x201, /* the second sequence of the dungeon's bank */
    AUDIO_MESSAGE_END = 0xC4, /* end of a message */
    AUDIO_FADE_CD_FAST = 0xB4, /* fades the CD stream fast (0xB0 ramp, mask 0x4: the stream task, parameter 0xF); also sent when a message goes on */
    AUDIO_PLAY_CD_CUE = 0x300, /* reads the current sound-stream cue and installs its pending sector range before playback setup */
    AUDIO_RESUME_CD = 0x4300, /* 0x300 cue-control group with mode 0x4000; dispatches AUDIO_RESUME_STREAM */
};

short SD_Call(int flags);

#endif
