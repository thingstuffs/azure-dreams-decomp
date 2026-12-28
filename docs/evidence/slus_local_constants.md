# Initialisers of locals in the executable

Three routines fill a local array from a constant that no other code reads. The C writes the values as the
initialiser of the local, and the compiler emits the constant with the routine. `config/slus_modules.json` gives
each file the place of its constant, in the same way as a switch table.

| Source | Routine | Constant | Section | Bytes |
|---|---|---|---|---|
| `src/engine/message/is_message_byte_in_lookup_set.c` | `is_message_byte_in_lookup_set` | 0x8002D03C | `.rodata` | 9 |
| `src/engine/audio/entry_test_sound_channel_availability.c` | `stop_effect_voices_of_loaded_banks` | 0x80032E0C | `.rodata` | 8 |
| `src/engine/texture/lookup_masked_byte_table.c` | `lookup_masked_byte_table` | 0x80080B20 | `.sdata` | 8 |

`tools/build/slus_rodata_trim.py` cuts both `.rodata` sections to the size of the constant. The three zero bytes that
follow the nine-byte constant, up to the next word, stay in the asset part after it.
