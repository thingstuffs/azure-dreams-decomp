# Glossary

Words that the pages, tables and comments of this project use in a fixed sense.

## The game's files

| Word | Meaning |
| --- | --- |
| SLUS | The executable `SLUS_006.14`. It is always in memory. |
| Container | One of the five files on the disc that hold code: SLUS, `MAIN.BIN`, `TOWN.BIN`, `DUNGEON.BIN` and the movie overlay. The first part of a row ID names it. |
| Overlay | Code that is loaded into memory only while it is needed. Overlays replace each other, so two routines can have the same address. |
| Image | A part of a container that is loaded as one piece. The build makes each one and compares it with the disc. |
| Bank | One of the dungeon's images. A bank holds the monsters and effects of some floors. |
| Resident | Code that stays in memory while the overlays around it change. |

## How the source is counted

| Word | Meaning |
| --- | --- |
| Row | A registered function or piece of data with a fixed ID, such as `town/func_800A201C`. The ID never changes, even when the function gets a name or moves to another file. |
| Translation unit, TU | One C file as the compiler sees it, with all its headers. It can hold many rows. |
| Home | The one C file that holds the source of a routine. |
| Placement | The same compiled routine linked at a second address or into a second image. It has a row but no file. |
| Member | A row inside a file that holds several. |
| Module | Rows that are compiled as one file on purpose, with a table that says why. |
| Partition | Functions of a mixed file that are compiled with another recipe. |
| Recipe | The compiler version and options of a file. |
| Link list | The table that says which compiled piece stands where in an image. |
| Map, byte map | The account of every byte of one image: C, library and other code, data, padding or unknown. |
| Census | The same account for the whole files on the disc, each byte counted once. |

## Proof

| Word | Meaning |
| --- | --- |
| Match | The compiled bytes equal the bytes on the disc. It does not prove a name or a type. |
| Import, imported gap | Bytes that the build copies from your disc because no C exists for them. They match by construction. |
| Gate | A check that refuses a change. |
| Preflight | All cheap gates in one command, see [PREFLIGHT](PREFLIGHT.md). |
| Landing | One commit on `master` whose images were all compared with the disc. Its account is in [landings/](landings/). |
| Decision 74 | A numbered ruling. [Decisions](DECISIONS.md) says what each means. |
| L0 to L5 | Quality levels of a row, see [PLAN](PLAN.md#quality-levels). |
| Genuine assembler | Sony's ASPSX. The build uses a free replacement and can compare the two, see [TOOLCHAIN_PSYQ](TOOLCHAIN_PSYQ.md). |
| Pin | A trick that forced a variable into a register. None is left. |
| Floor | A place where no single legal prototype gives the right bytes. It is listed with its reason. |

## Marks in comments

| Mark | Meaning |
| --- | --- |
| `BYTES:` | The line looks odd, but plainer C gives other bytes. The comment says why. |
| `PAD:` | These bytes of a record keep its layout. Nothing was seen to use them. |
| `UNION:` | Why this union is one object with two uses, see [the union policy](union_policy.md). |
| `BUG:` | A mistake of the original game, kept because the bytes need it, see [BUGS](BUGS.md). |
| `Unprototyped:` | Why this call has no full prototype. |

## Names

| Form | Meaning |
| --- | --- |
| `func_800542A4`, `D_` and the address | A function or data object known only by its address. A routine that has a name keeps such a form as its ID. |
| `w_8003D5A4` | A row of the executable, named after its address |
| `unk_1C` | A field at offset 0x1C whose meaning is not known |
| `S_` or `Rec_` and an address | A record layout made by a tool. It waits for a real type. |
| `cherrl` and `cheriru`, `cheril` | One person, Cherrl. The flags of the game spell the name in several ways, and a flag keeps its spelling. |
| `selfi` and `selfy`, `slefy` | One person, Selfi; the other spellings are those of the flags. |
| `nico` and `niko` | One person, Nico; `niko` is the spelling of the flags. |
| `patty` and `paty` | One person, Patty; `paty` is the spelling of the flags. |
