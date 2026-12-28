# One change from start to finish

This page follows one small change through all the steps. You need a finished [build](BUILD.md), because the proof
compiles code and compares it. The proof also needs `clang`. Words you do not know are in the [glossary](GLOSSARY.md).

The example is a routine of the town that says whether the player can pay a price.

## 1. Find the code

You may come from a debugger or an old note with an address. The row ID leads to the file:

```sh
python3 tools/source_layout.py path town/func_8059E6D8
```

It prints a path that ends in `src/town/scene/pool/has_money_at_least.c`. The other direction works too, and shows
whether the file holds more than one row:

```sh
python3 tools/source_layout.py ids src/town/scene/pool/has_money_at_least.c
```

Here it is one row, so nothing else depends on the inside of this file.

## 2. Understand it

The file holds one statement:

```c
s32 has_money_at_least(s32 minimum) {
    return town_scene_root->town_state->town_money >= minimum;
}
```

`town_scene_root` leads to the state of the game, and `town_money` is the word at 0x2D5C of
[`GameState`](../include/shared/game_state.h). The [save data page](guide/save-data.md) says the same about the saved
game. So the comment above the routine, "Check whether the stored value meets the minimum", can say more: the stored
value is the player's money.

That is the evidence for this change: the type of the field and its other uses. For a new *name* you would look for a
string, a table or the callers ([choosing a name](EVIDENCE.md#choosing-a-name)).

## 3. Record the state before the edit

```sh
mkdir -p build/review
nice -n 10 python3 tools/typing/tu_identity.py snapshot \
    --edit src/town/scene/pool/has_money_at_least.c --workers 4 --receipt build/review/before.jsonl
```

This compiles every file that includes the one you want to edit and keeps the results. For most C files that is the file
itself. For a header it can be thousands.

## 4. Edit

Say what the routine does and call the parameter what it is:

```c
/* Returns 1 when the player has at least this much money, otherwise 0. */
s32 has_money_at_least(s32 price) {
    return town_scene_root->town_state->town_money >= price;
}
```

## 5. Compare

```sh
nice -n 10 python3 tools/typing/tu_identity.py compare \
    --receipt build/review/before.jsonl --workers 4 --results build/review/after.jsonl
```

It prints (shortened):

```text
{"tus": 1, "identical": 1, "changed_or_error": []}
```

One file was compiled again and is the same as before, byte for byte. A name and a comment leave no trace in the
result, so this is what you expect.

Now try something that looks equal. For every price above zero, "at least the price" is the same as "more than the
price minus one":

```c
    return town_scene_root->town_state->town_money > price - 1;
```

The same command now ends with exit status 1 and names the file:

```text
{"tus": 1, "identical": 0, "changed_or_error": ["src/town/scene/pool/has_money_at_least.c"]}
```

The compiler makes different code from the two lines, so the second one no longer gives the bytes of the game. This
is the everyday work of the project: of several ways to write a thing, find the plain one that also gives the right
bytes. Take the line back.

## 6. Prove the whole

```sh
make -j4
make check
```

`make check` compares all images with your disc, and its last line begins with `CHECK N/N images SHA-1 MATCH`. With Sony's assembler
installed, run `make genuine-check` too.

## 7. Run the cheap checks and hand it in

Commit, then run the preflight against the commit you started from:

```sh
git commit -am "has_money_at_least: say that the value is the player's money"
python3 tools/preflight.py --base HEAD^
```

It names the step and the reason if something is wrong. Without the maintainers' private inputs a good
run ends with `INCOMPLETE`. Open a pull request with the reason for the
change and the last lines of `make check`. [Contributing](../CONTRIBUTING.md) has the house style and what a report
should contain.

## What changes with other kinds of work

| Change | What is different |
| --- | --- |
| A new name for a function or global | Also change `config/names.tsv`, the header and all callers |
| A field or type in a header | The snapshot covers every file that includes it |
| Moving a file | The tables of the [layout](LAYOUT.md) move with it, so plan that together with a maintainer |
| A page or comment in a page | Steps 3 to 6 fall away; run `python3 tools/docs/check_links.py docs/WORKED_EXAMPLE.md` with the page you changed |
