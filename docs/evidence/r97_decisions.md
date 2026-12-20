# Round 97 decisions (pickup 2026-10-06 evening; owner: "go with your recommendations, act on them")

Numbering continues docs/evidence/r96_decisions.md (items 1-15). The owner reviewed the round-96 SECOND LOOK list
and the pickup recommendations and agreed with all of them (2026-10-06).

16. **Round-96 second looks 1, 9, 11, 14 ACCEPTED as decided** (800A56D0 sibling clamp, rodata_owners for
    non-module rows, 819613A8 `&= 0xFFFF` before u16 stores, w_8005947C empty stub takes the status byte).
    Item 10 (load-bearing one-trips): ACCEPTED as statement-macro bodies - the 85 rows in
    ledger/onetrip_loadbearing.jsonl are no longer counted in STATUS's `do{}while(0)` scaffolding row (status.py
    reads both one-trip ledgers); the ledger stays visible and a row re-opens only with a new mechanism idea.
17. **Item 6 RESOLVED: func_80018A70 takes the three arguments its caller passes.** `main` has no rows in
    0x80018000-0x80019500, so 0x80018A70 is overlay-loaded code; its definer (src/dungeon/func_80285A70.c) sits in
    the same dungeon window block as the caller (func_802831D8). Retail's caller loads $a0-$a2 before the jal (the
    arity-0 call is total 6), so the call is byte truth. The definition was `void (void)`; it is now
    `void func_80018A70(void *caller_state, u32 block_extent, u32 color_command)` - unused parameters, byte-neutral
    (verify exact, total 0; the gate is not needed for that row: true_name + rowbase proven) and the caller's extern
    now agrees with the definition. Same direction as item 14 (the caller's bytes are the evidence for a callee whose
    body never reads its parameters).
18. **Item 8 stays REFUSED (pad-word struct cast at re-read sites).** Evidence found: main/func_8001B7F8 declares
    `PadState { s32 held; s32 unk_04; s32 pressed; }` at D_801379A8, so 0x801379B0 is `.pressed`. Reading EVERY
    access through that struct in the two main rows is NOT exact (8001EFC4 total 31 li-expansion, 8001FDA0 total 21
    code-motion), so the original did not spell these rows as plain struct reads; the held candidate's pun at
    selected sites only is still compiler imitation. Volatiles kept. No C row writes these words (all accesses are
    reads), so whether `volatile` is the original's (a pad/VSync callback writer) is open. Type phase 14: one
    declaration (PadState) for the six spellings, volatile where exactness needs it (OPEN_ITEMS 26).
19. **Hard basket +2: dungeon/func_819112CC, slus/w_800463EC (OPAQUE-BASE/LOOP).** Both were served by agent D and
    agent A at their current texts and worked by the agent F OPAQUE-BASE lane (a round-95 lane) and a round-95 lane; they
    are the loop.c-invariance siblings of 81910A9C. Normal lanes skip them (basket 31 -> 33 rows).
20. **Held candidates need more work (owner 10-06)**: a round-96 lane/held (false 2-arg prototype, OPEN_ITEMS 23),
    main/func_8000F774 fake dependency (OPEN_ITEMS 25).
21. **slus/w_8004CAA0 register globals: surfaced, not yet counted as pins.** `$sp` is real machine state (stack
    switch to scratchpad 0x1F8003FC); keeping only `$sp` bound is not exact (total 16, length drift), so the
    `$3`/`$8`/`$5` bindings are doing pin work. pin_census.hidden_asm now reports file-scope global register
    variables as `reg-global` (4, this row only) and STATUS prints them in the hidden-scaffolding line. Provenance
    call pending (OPEN_ITEMS 24).
22. **Lost-compiler search, one more time (owner 10-06).** A low-IO `find /` (ionice -c3) for cc1/cc1psx/ccpsx/
    aspsx/cpppsx binaries and PsyQ/SDevTC/DTL archives found 235 cc1 files = 22 distinct binaries, every one already
    catalogued (fidelity_lostcc_A_sn_binaries.md, fidelity_step1c_compiler_inventory.md: SN32 0002/0004, SN16,
    DTL-S3040 2.7.2, 2.5.7/2.6.0/2.6.3, 2.8.1 SN 4.0.0010, 2.95.2 4.0.0030, egcs 2.91.66 and our rebuilds).
    Nothing new on disk. Targeted follow-up: the 39 gcc2 trunk snapshots hunt B left built
    (work/fidelity/lostcc/B/bin, 970403-970802 + 2.8.x variants) run on the pin-erased OPAQUE-BASE rows
    (evidence from a private lane (not published)) - **RESULT: NEGATIVE.** Harness calibrated (pinned texts: identical bodies
    under cdk and r13838-noeh on all six rows; r13838-noeh = cdk on 58/58 erased rows). Over 41 cc1s (hunt-B set +
    r14477): no snapshot makes 81329AC4 (17), 800AED64 (39), 81910A9C (161), 8196096C fence-free (12), 819112CC (356)
    or w_800463EC (126) exact, and none changes the deciding order (81329AC4: the D_800E296C RMW still sinks below the
    lhu + three sh $0 page stores; 8196096C: the D_80027374 lui/addiu + lhu 4($4) still hoist above the scratch sw's),
    including r14536rev / r14639rev (hunt B's closest model of the lost production compiler). 58-row erased sweep
    (17 representative cc1s): no row exact anywhere; 52/58 erased bodies = cdk at every snapshot 04-03..07-10; only
    818B6AFC improves (62 -> 45, FSF 2.8 releases; not an OPAQUE-BASE row). Verdict: "a different 1997 gcc2 revision
    explains OPAQUE-BASE" is refuted for every compiler we hold; only an unpublished Cygnus-internal branch remains
    untested (no such cc1 exists locally). OPAQUE-BASE stays in the basket as a source question.
    Addendum (archives): the search's .zip/.img/.lzh/.7z hits are either already extracted hunt archives, game disc
    images (two Azure Dreams prototypes in ~/prototype, a non-toolchain bfm.img) or SDK archives whose cc1s are known -
    the one never-extracted SDK zip (toolchain/psyq/_archives/PSYQ_SDK.zip) holds CC1PSX 2.95.2 BUILD 4.0.0030 and
    2.6.3, both already catalogued (sha 0755e509f1.., d383902b6e..). Nothing left behind.
23. **dungeon/func_800A8714 (a round-97 lane, 1 -> 0): the function-scope `idle_ally_range` also carries case 36's
    x_delta copy** (`idle_ally_range = x_delta; x_delta <<= 16; ... distance = idle_ally_range;`) - one variable
    in two roles in different switch cases: the accepted two-role temp class (r93/r94 trades, r96 decision 11's
    w_80047054). Mechanism (REPORT.md): a copy target whose last mention is this block never becomes the cse class
    head and shares $16 with distance; the in-place shift stops local-alloc optimize_reg_copy_1. SECOND LOOK: yes
    (the reuse exists for its allocation effect, the same reason item 11 was flagged; w_80047054's reuse was codegen-neutral).
    800995D0 (store reordered after an independent global read, roles split into locals) and 8028BAA4
    (`entry = &a[i]; entry--; x = *entry;`) are ordinary C. SECOND LOOK: no.
24. **dungeon/func_81989558 (a round-97 lane, 1 -> 0): a static inline `grid_cell(grid, row, col)` accessor** (16 x 16
    grid of 4-byte points; `grid += row << 6; col <<= 2; return grid + col;`) replaces the open-coded case-1 address;
    ASM_KEEP_NV(ring) gone. Mechanism: the inlined `col` is set twice inside the loop, so loop.c
    consec_sets_invariant_p (loop.c:2951) refuses it as a movable and ring*4 is not hoisted / spilled (.cse/.loop
    dumps). An accessor function for a grid is ordinary C (same family as the OT_* macros, decision 13); it is used
    at ONE site (case 2 through the same helper scores 20), which is the weak point. SECOND LOOK: yes (single-use
    helper whose shape matters to loop.c; refuse -> revert to the KEEP and record in ledger/refused_trades.jsonl).
    Kit note: the lane's tools/loopsum.py (loop movables per candidate) found this - harvest into lanekit.
25. **REFUSED: slus/w_80054B08 negated-base subtraction (a round-97 lane, exact at 1 pin, 3 -> 1).** The candidate
    writes `offset_base = -offset_base; status->field14 = second_offset - offset_base;` for `second_offset +
    offset_base`: cancelling arithmetic whose only job is a second set of offset_base through flow (combine erases the
    negation) - the refused fake-dependency class. The literal 0xFFFFFF masks in the same candidate are natural but
    alone give 1 pin at listing 2 / total 2. Candidate moved to the lane's held/; ledger/refused_trades.jsonl records
    what matched and the next lead (a real second set). SECOND LOOK: no (owner rule: still refuse fake deps).
26. **(r98) Per-row compiler evidence for two stock town rows** (a round-98 lane EVIDENCE.md; owner reminder that the
    epilogue pattern was studied before - the brief separated the step-1b production-compiler epilogue oddity, which
    constrains game code only, from the 2.6.3 reorg needed-set signature). town/func_808B2B04 stays 2.6.3-G0
    (supported: faithful 2.6.3/2.7.2 reorg traces reproduce the 2.6.3-only rule; the census module merges two index
    groups). town/func_806D30B4 stays 2.6.3-G0 (provisional: exact at 2.6.3, 6 off at 2.7.2, /20 expansion matches
    2.6.3; neighbours non-discriminating). Recorded in ledger/recipe_evidence.jsonl (row-scoped; the module census is
    not widened); STATUS's wrong-compiler tracker skips them while they stay at that cfg. main/func_8001C4D8 is the
    opposite case: its card-UI object is stock code, so its cdk recipe is a fit (best text total 5 at stock 2.7.2,
    open). **Revised (owner 10-07: decide compilers on the evidence; where it does not decide, leave UNCONFIRMED and name
    what would confirm):** 808B2B04 = supported (exempt); 806D30B4 = UNCONFIRMED - stays in the tracker, and
    ledger/recipe_evidence.jsonl `to_confirm` lists the measurements (a discriminating construct elsewhere in the same
    object, the object boundary near 0x653018-0x653434, or a 2.7.2-exact text). SECOND LOOK: no.
27. **(r98) The main_seg3 object (806D2898..806D35DC, 21 contiguous rows) is stock 2.6.3 - CONFIRMED** (a round-98 lane
    VERDICT.md). The only 2.7.2-only signal (806D2C3C) was text: computing the loop-invariant control word before
    the loop makes it exact at both stock compilers (landed). The two rows that did not build at 2.6.3 had `//`
    comments (landed as C89 comments; exact at both). 806D30B4's /20 expansion is 2.6.3-only under every natural
    spelling (expmed highpart: 2.6.3 `=d` mfhi into $a2 vs 2.7.2 `=h` + reload via $t1). 806D30B4 -> confirmed in
    ledger/recipe_evidence.jsonl. The census module main_seg3.c also holds 7 non-contiguous rows (8094D004..80950CC0)
    that are a different grouping; the census still names stock 2.7.2 for the module (most rows are exact at both).
    Next (CPU, no lane): re-run the module recipe census with the contiguous object split from the 7 outliers.
28. **(r98) sn_main index 77 (808B2B04..808B3620, 13 rows) is stock 2.6.3 - CONFIRMED** (a round-98 lane VERDICT.md).
    The only counter-signals were text: 808B2B98 / 808B2CB0's `addu` operand order comes from `p = base + q` (2.6.3
    expand_binop puts the REG ahead of the MEM operand); `p = base; p += q` is exact at both stock compilers (landed).
    808B34B0 did not build at 2.6.3 because of a `//` comment and a typedef-level `__attribute__((packed))` (C89
    comment + packed on the u32 member: exact at both, lwl/lwr kept; landed). 808B2B04's 2.6.3-only reorg needed-set
    witness then decides the object; 808B2B04 -> confirmed in ledger/recipe_evidence.jsonl.
29. **(r99) Composite rows are CARVE DEBT, not accepted source** (owner question 10-07: does keeping them make sense?). The
    `asm("func_X")` prefix of a composite row is another function's jump table or overlay data (e.g. dungeon/func_80283000:
    a table of code addresses 0x8001D4FC..0x8001E944 before func_8001607C's code; elsewhere Shift-JIS message text) that
    retail's overlay linker placed before this row's code; the original source had it in its owning module's .rodata/.data.
    r95 item 8 kept the spelling because it reproduces the bytes honestly, and named a re-carve as the long-term fix. So:
    STATUS lists them on their own "carve debt" line (112 rows) - not in the generic inline-asm row, and not as accepted;
    levels.py keeps them as L5 `inline_asm` residue (L5_EXCLUDE_COMPOSITE_ASM stays False). Resolution = module placement:
    a module built as one TU emits its switch tables / data in its own sections and the prefix arrays and `.size` stamps go
    (a round-99 lane "complete function + data accounting"). Also r99: town/func_808BB138's r98 tail-lane text turned a
    tail_jump into two LABEL_AS_CALL fidelity sites (func_800009FC / func_80000A24) - in a round-99 lane*. Lander: equal-pin
    prototype / typing lanes land via READABLE_LANES=<lanes>; tools/land_admit.py admits live fidelity-site reductions.
30. **(r99) LOCAL-GLOBAL class (a round-99 lane):** 81888810 / 8188E3A0 1 -> 0 landed - the address assignment folded into its
    first use as the last term of the x-sum (`... + (lower_right = &vertices[...])->x) >> 2`; an assignment inside an
    expression = uglier but pure C, owner ruling). The column was never global in retail: a longer local-alloc life
    (lreg_explain GEOMETRY "live past uid U") is the lever. REFUSED: 818B6AFC's always-false `if ((u32)tick >> 16) abort();`
    (byte-exact pin-free, but the check exists only to give flow a block boundary - same class r98 declined); recorded in
    ledger/refused_trades.jsonl with the lead. Hard basket 32 -> 30 rows. SECOND LOOK: no.
31. **(r101) Carve-debt re-carve representation (orchestrator, delegated):** for the 61 b-route prefixes whose table
    consumers have clone templates (a round-100 lane PREFIXES.tsv), each unregistered physical consumer becomes its OWN
    row (split record + rowbase record + C file copied from the template with its bank's own addresses) - `instances` in
    ledger/splits is a count only and no c_path serves two records, so this is the existing representation, not a new
    one. The composite prefix splits into owner-specific data rows (r95 item 8 / 116005735 precedent): each jump table
    owned by its consumer and written as `func + offset` against that consumer's symbol; entry/vector/numeric words as
    their own data rows with census-evidenced owners (unknown owner = own address-named data row, recorded as
    owner-unresolved); the `asm("func_X")` alias + `.size` stamp leave the composite row. Native table emission by the
    consumer's own switch stays the later module-placement step. Lanes a round-101 lane (rc1 pilot), the 2 GAP
    functions in a round-101 lane, module-gate native .rodata in a round-101 lane. SECOND LOOK: yes (row identity).
32. **(r105) A prefix that crosses a bank boundary is split AT the boundary (orchestrator, delegated).** town/func_806D23A4
    (packed CD pairs [0x651000,0x652800) / [0x652800,0x654000), both to 0x80016000) and town/func_80950CC0 (candidate
    0x8D1000 boundary) hold bytes of TWO load images. Representation: one rowbase record PER load image, each with its
    own placement receipt (loader call / packed record / descriptor consumer) and its own delta, never one record or one
    uniform delta across the boundary; the prefix becomes per-image data rows (decision 31 shapes: owner by explicit use,
    else owner-unresolved) that partition the original extent exactly; the registered body keeps its row id. An image
    whose receipt is not found stays HELD for that side only - the other side may land if its window proves alone.
    SECOND LOOK: no (follows decision 31 + the r103 brief's "no overlapping/spanning region without a load receipt").
33. **(r105) An orphan code fragment is stale-image residue DATA, not code (orchestrator, delegated).** town/func_802F100C's
    trailing 372 B at file [0x271220,0x271394) equal the tail of MAIN's func_804081AC [0x2711AC,0x271394) (same file
    offsets); TOWN zeroes the parent's first 116 B incl. the prologue, so no callable TOWN entry exists (a round-103 lane).
    Representation: the 488 B at the parent's exact extent [0x2711AC,0x271394) become ONE data row (bytes as `.word`
    data in a C initializer, zero head kept as zeros) named for its address, `ownership_status: owner-unresolved`,
    `residue: stale-image` with the MAIN parent id and the byte-equality receipt in its evidence; the rest of the prefix
    (104 B u16 table, remaining zero pad) are ordinary data rows. Never a rebuilt prologue, an invented entry, or C that
    claims to be TOWN code. Levels/STATUS count it as data (no fidelity site). SECOND LOOK: yes (a new residue class).
34. **(r105) Bank loader receipts before tool changes (orchestrator, delegated).** own3's static receipt (DUNGEON loader
    func_800A982C, selector s -> LBA 0x607F + (s-1)*12, 12 sectors to 0x80024000; DUNGEON extent LBA 0x3016) puts every
    normal-selector bank on a 0x6000 grid from file 0x1834800. All three held modules and both GAP functions sit on it
    (arithmetically consistent - only selector 49 has a receipt so far; per-selector receipts pending a round-105 lane: 1870800 = selector 11 incl. its callback at +0x7DC; 197281c = 54, assets to +0x9A8; 7e6a5800 = 56, grid to
    +0x35B8; GAP A = 44 at +0x1408 -> base 0x80025408; GAP B = 65 at +0x58C -> 0x8002458C). Where a receipt proves ONE
    load covering both of 1870800's adjacent intervals, one region record spanning them is the r103 brief's permitted
    representation and the r103 adjacent-regions gate patch is NOT landed (it voids every certificate for no consumer);
    it lands only if a module is found that genuinely needs two loads. SECOND LOOK: no.
35. **(r105) Placement-independent data rows may be gated without a proven rowbase region (orchestrator, delegated).**
    The window gate links a rodata-owner row at its proven true vram (overlay_local_gate.py:1660) because relocated
    words (pointers) only come out right at the right address. a round-105 lane's three town/func_802F100C rows (104 B
    u16 table, 312 B zero pad, 488 B stale-image residue) compile to objects with ZERO relocations, no undefined
    symbols, no text (evidence/D_802F*.object.txt, data_object_accounting.json): their bytes cannot depend on the link
    address, so the region requirement protects nothing there and only keeps decision 33's representation out.
    Ruling: a rodata-owner segment with no proven region links at the window's own linear vram IF its object has zero
    relocations, zero undefined symbols and an empty .text (asserted by the gate, fail-closed otherwise); the window's
    full byte compare is unchanged; such rows are recorded `placement: unproven` (no L4 module placement, no rowbase
    claim). Any row with a relocation still needs a proven region. Tool lane with tests + gate --all + a real
    certification run; then 802F100C lands as decision 33 drafted it. SECOND LOOK: yes (gate tool change).
36. **(r106) An identical-arm test on a field retail really loads is accepted, its unknown bit commented (orchestrator,
    delegated).** GAP B dungeon/func_81994D8C (a round-106 lane): retail loads `lhu actor+0x98` at five sites and then
    discards it. `fl = pl->unk_98; fl &= BIT; if (fl) S; else S;` keeps exactly that load (the and-insn writes its own
    pseudo, no REG_DEAD note, jump2 deletes branch + and but stops before the load). The read itself is retail-evidenced
    - the original source read the field there and its two outcomes compiled identically (e.g. equal constants) -
    which is the owner's "same statement in both arms is likely original copy-paste" ruling, not a fake dependency.
    Unlike the refused 818B6AFC always-false check (it ADDED a test retail lacks), nothing is added that retail does not
    execute. The BIT is not encoded in any byte: the text must say so (`/* +0x98 bit unknown: retail reads the field,
    both arms compile identically */`), never imply evidence; prefer a bit the sibling census tests on the same actor.
    SECOND LOOK: yes.
37. **(r108) Weak groups inside one bank image merge when one whole-bank TU reproduces every section placement
    (orchestrator, delegated).** a round-108 lane found existing L3 rows inside banks 19de800, 7ce800, 1960800, 18a0800,
    1924800, 19c6800, 1918800 assigned to OTHER weak ledger groups. No weak dungeon group spans two bank images (census
    10-09: 443 groups, 0 multi-bank), and the "other" groups are naming twins of the same image (e.g. ovl_7e67b800.c =
    delta 0x80024000 - 0x19A8800 = bank 63 = ovl_19a8800.c; r107 gap1 reassigned func_819892A4 on that basis). An image
    can still hold several TUs, so the deciding evidence is layout: if ONE TU over the whole bank is byte-exact (GNU +
    genuine ASPSX + retail) INCLUDING the placement of every compiler-emitted rodata/data section (jump tables,
    strings, records - separately compiled TUs would each place their own), the bank is one TU and its weak groups merge
    into the bank module (guarded reassignment records citing the selector receipt + the whole-bank proof). A bank with
    nothing to discriminate (no TU-owned rodata, both partitions admit the same relocations - 7e6a5800) stays HELD.
    SECOND LOOK: yes.
38. **(r108, owner-approved 10-09) Grid banks are modelled as ONE TU; the TU boundary is not observable - amends 37.**
    Measured for dungeon_ovl_7e6a5800 (bank 56) and the family: SLUS TU starts are uniform mod 16 (221/205/217/231 over
    874 TUs, like in-TU functions) -> the linker does not pad objects; every evidenced owned data row in a grid bank sits
    in the head ahead of all text, none between code rows -> the linker groups sections across objects, so rodata
    placement cannot separate one TU from several (this corrects item 37's "layout" criterion); bank 56: one recipe
    (2.7.2-cdk-G0 x23), no byte-identical helpers, calls cross both ways, followers own no rodata (the one switch has 4
    cases -> compare chain), head = entry pointer + the entry's own 5-entry table. The only basis for its 1 + 22 split
    was census naming (delta-named ovl_7e6a5800 vs file-named ovl_197eb88). Ruling (owner: "go with the recommended
    approach"): every grid bank is ONE native TU; weak groups inside one bank image merge into it; membership evidence
    states `tu_boundary: "not observable (section-grouping link, no static duplicates, no recipe change)"` - the module
    certifies that this one-file source reproduces the image exactly, not how the original files were split. A bank
    that shows real multi-TU evidence (duplicated static helpers, data between text runs, a recipe change) is HELD as
    genuinely multi-TU. 7e6a5800 joins the next module lane. SECOND LOOK: no (owner-approved).
39. **(r109, owner-approved 10-10) A no-op read-modify-write that keeps a retail-evidenced read is accepted.** GAP B
    dungeon/func_81994D8C (a round-109 lane v52, byte-exact 873/873, promoted at 0x8002458C): retail performs `lhu
    actor+0x98` at five sites and discards it; at three of them retail's sched2 order needs the read to have NO in-block
    consumer at sched2, which the decision-36 identical-arm form cannot reach (MECHANISM.md section 4). The accepted
    spelling `p->unk_98 = p->unk_98;` gives the load a consumer through flow/combine/sched1; reload_cse_noop_set_p then
    deletes the same-value store, so the output holds retail's read and nothing retail lacks. Owner 10-10: accept "if it
    genuinely did the read" - plausibly a flag macro / define-driven update whose constants fold to a self-assignment in
    the retail build (a debug build may set a different value). Conditions: the read must be retail-evidenced at that
    site; the source comment says what is reconstructed (`/* +0x98 write-back: retail reads the field, the unchanged
    store compiles away */`); a self-assignment that keeps a load retail does NOT perform stays a refused fake
    dependency. Distinct from the refused `+ zero` (an added operation with no retail counterpart). SECOND LOOK: no.
40. **(r112) A re-carved row keeps its historical composite baseline record (rc1 precedent).** dungeon/func_81994800
    (GAP B prefix re-carve, decision 31): raw/dungeon/func_81994800.c is the frozen composite text (92 B data prefix +
    168 B body, 260 B); its ledger/baseline.jsonl record (65 words exact, 2026-09-07) measured that composite carve. The
    re-carve moves the 92 B into a data row; the fresh production window proves the 92 B data / 168 B code partition
    (a round-111 lane). Ruling: keep the historical record as the L0 fact about the frozen raw text, as for
    dungeon/func_80A1D000 (r101 rc1: 150-word composite record, row now 468 B); no invented 42-word raw measurement.
    The current partition is proven by the production window, not by the baseline. SECOND LOOK: yes (a data-row-aware
    re-baseline tool would let the record match the current carve; data-row baselining is an open tool gap, r105).
41. **(r112) DUNGEON bank 41 (file 0x1924800) is THREE TUs: a recipe change inside the bank (decision 38's criterion).**
    a round-112 lane (evidence from a private lane (not published)): func_819059A0 (runtime func_800251A0, 244 B) is exact
    only WITHOUT sched1 (`-fno-schedule-insns`, its registered row recipe); in the one-TU build at the bank recipe 3 words
    (1134/1138/1139) differ in ~370 pure-C compiles, all 315 dependency-legal orders of its 7 prologue statements included.
    Mechanism: sched1's birthing boost (single-set plain-register dest -> priority 0x7f000001) applies to the lui of
    D_800267B8 and the ticks load but not the status copy (SUBREG dest of the s8->s16 extension), giving 26,20,16; retail's
    16,20,26 is the unboosted / unscheduled order; the HIGH pseudo is always single-set (mips.md + cse), so no C lever.
    The whole bank at -fno-schedule-insns changes 7 other functions' lengths (10,228 vs 10,080 B); both neighbours need
    sched1. Layout cannot separate TUs (decision 38: section-grouping link; contiguous, no padding, no static callee).
    Ruling: model bank 41 as three consecutive native TUs in one load image - [head .. func_80025080], func_800251A0 alone at
    its row recipe (2.7.2-cdk-G0 -fno-schedule-insns), [func_80025294 ..] - not one TU with a per-function flag. The
    equally consistent alternative (one TU, a compiler-behaviour difference for one function) is not separable by any
    measured evidence; the split is the model that reproduces bytes with recorded recipes. SECOND LOOK: yes.
    **WITHDRAWN (owner 10-10, same day):** an "impossible in C shape" verdict is not accepted, and a per-row flag
    (`-fno-schedule-insns`) is a compiler/flag-ALIGNMENT target, not multi-TU evidence. Duck from sched.c: retail's
    16,20,26 needs (1) insn 16 unboosted - its consumer outside the block at sched1 (initial ready list never runs
    adjust_priority), reg_n_sets != 1, or dest not live when ready - or (2) insn 26 ALSO boosted (plain single-set REG
    dest that cse does not copy-propagate) so LUID breaks the tie 26 > 20 > 16, or (3) 16 queued (cost > 1 / extra
    dependence). Bank 41 stays ONE TU (decision 38) pending that work.
42. **(r117, orchestrator, delegated) A descriptor in the runtime-proven TOWN scene-descriptor array is placement evidence
    for its image even when no code selects it.** a round-115 lane found the scene loader (set_next_scene 0x8003BAF8 ->
    commit 0x8003BD34 -> load_cur_scene 0x80053C6C -> Control_CD(6, record) -> CD ring 0x80083968; dest = (w0 &
    0x7FFFFF)|0x80000000, sectors = w0>>23, LBA = w1) and confirmed it in four savestates (sstate5 mid-flight: record
    0x8001C27C, ring entry 15, slot = TOWN 0x617000). Descriptor 16 (TOWN [0x652800,0x654000) -> 0x80016000, 3 sectors)
    has no selecting door (a cut room); its record is in the same array and the consumer reads +8 for any descriptor, so
    town/func_806D23A4's next side is placed at 0x80016000. Evidence: docs/evidence/town_scene_loader_receipt.json.
    SECOND LOOK: yes (owner may prefer decision 32's d15-only landing).
43. **(r117, orchestrator, delegated) Internal link evidence places an image that has no loader.** The six TOWN images
    [0x8CD000,0x8D2000) are the only 6 of 54 scene images with no loader (likely development stand-ins for the room 0x16
    interior). At base 0x80016000, 25 of 26 internal calls and both header entries land on function starts (almost none
    at +-0x800). Accepted as placement for town/func_8094D004 and town/func_80950CC0's data sides, recorded as
    `placement: link-evidence` (distinct from loader-receipt placement). SECOND LOOK: yes.
44. **(r118, OWNER ruling 2026-10-13) A plain integer page pointer is admissible where retail's load order proves a
    non-constant base.** a round-118 lane (agent F #3; REPORT.md + LEARNINGS.md in evidence from a private lane (not published)
    a round-118 lane) traced cdk sched.c: memrefs_conflict_p reduces LO_SUM/HIGH addresses to their CONSTANT_P symbol, so a
    symbol-relocated load never depends on the sp-based prologue saves. Retail schedules the page-word load after every save, so
    its base was a register the alias code could not reduce: an integer page (`lui $r,0x8001` + reg+offset), which cc1 keeps in
    a register only when it has >= 2 uses (combine folds a single-use constant SET). Admitted only with (a) >= 2 genuine uses of
    the page or the proven save dependence, (b) this record cited at the site, and (c) for SLUS, a full image SHA-1 MATCH plus a
    rebaseline (the HI16/LO16 relocation words were our pinned-object reference, not retail evidence; precedent f9c78e692).
    The general rule "no literal address where a symbol exists" stands everywhere else. First rows: dungeon/func_81329AC4,
    slus/w_80042560. dungeon/func_813274E4 stays pinned (a single page access). SECOND LOOK: no (owner decided).
45. **(r118, OWNER ruling 2026-10-13) A one-arm conditional over a retail-evidenced value, whose arm sets a local nothing
    reads, is admissible.** a round-118 lane (REPORT.md + LEARNINGS.md in evidence from a private lane (not published)
    a round-118 lane) traced the dead-instruction class: retail's dead load/copy/reread is the operand of a conditional branch whose
    only statement stored to a never-read local. flow deletes the store but keeps the test's operands live; jump2 (after reload)
    deletes the jump-to-next branch; jump.c delete_computation (3594) fails to delete the operands across a SUBREG dest, a
    CALL_INSN, a JUMP_INSN or a CODE_LABEL; sched2 keeps flow's stale blocks, so the load delay stays a nop (the fingerprint). An
    EMPTY arm is deleted at jump1 and loses the load, so the original arm held a statement. The most plausible origin is a
    vestigial or debug-era set-but-unused local. Admitted only with: (a) the condition reads a value retail really loads (the nop
    fingerprint or a pass trace proves it); (b) the arm sets an EXISTING local that nothing reads; (c) byte-exact, emitting nothing
    retail lacks; (d) one site per removed pin, with a site comment citing this record; (e) no signature, prototype or arity change
    to make it work. Tracked in ledger/recipe_trades.jsonl (kind dead_branch) and STATUS.md. First rows: dungeon/func_8105A724,
    dungeon/func_800A3D40, dungeon/func_81339F68. dungeon/func_80B467DC's proof needs a fabricated second parameter (condition e)
    and stays pinned. SECOND LOOK: no (owner decided).
    ADDENDUM (r118, 10-13): dungeon/func_80B467DC is NOT a condition-(e) refusal after all. func_80173FDC is an effect callback:
    func_8004491C registers it and the runner func_800402F4 calls `callback(entry->data, entry->callback_arg1,
    entry->callback_arg2)` (typedef Callback (void *, s32, s32)), so retail enters it with a real $a1. Its true signature is the
    three-argument handler; the second parameter's variable is reused as the loop-carried successor node. Lands 2 -> 1 under
    this decision. Lesson (owner): check how a function is reached before calling a parameter fake.
46. **(r118, OWNER ruling 2026-10-13) A never-taken arm over a never-reassigned local, which combine folds only after flow
    has counted it, is admissible as a tracked reconstruction.** a round-118 lane rounds 1-3 (REPORT_round1.md, REPORT_round2.md,
    REPORT.md in evidence from a private lane (not published)) on dungeon/func_80DE48EC: retail's 80-byte frame
    has 20 unreferenced bytes above output's reload spill, and its `a0 <- actor` copy precedes the X-table add. At cdk only code
    that dies after combine reproduces both: combine folds `if (result != 0)` (result set once to 0) after flow counted the arm,
    so sched1 sees x_delta's second set (no birthing boost), global/reload spill two never-assigned s16 locals read in the arm
    (live from entry across 9 calls, full s-register pressure) into 8-byte narrow slots (cdk reload1.c 2509-2510), and jump2
    deletes the arm. Evidence: a census of 6,141 pin-free cdk rows finds no other source of an unreferenced reload slot above a
    spill; in-block temporaries and natural aggregates (BLKmode on MIPS) leave none; the genuine PsyQ 4.1 CC1PSX.EXE
    (SN32.3.7.0004) produces output identical to our cc1 on these texts. The most plausible origin is leftover code whose flag
    and assignments were edited out. Admitted only with: (a) a byte proof that the arm emits no code; (b) the test reads a local
    whose only assignment is its initialiser; (c) one site, with a comment citing this record and stating that the arm BODY is
    a reconstruction (the bytes fix its shape, not its content); (d) no signature, prototype or arity change made to fit it.
    Tracked in ledger/recipe_trades.jsonl (kind dead_arm) and STATUS.md. First row: dungeon/func_80DE48EC (4 -> 0 pins, recipe
    2.8.0-G0 -> 2.7.2-cdk-G0, rule 2 false). Refused precursors: one-member compound-literal wrappers (steering CLOBBERs). SECOND
    LOOK: no (owner decided).
    AMENDMENT (r118, OWNER ruling 2026-10-14): decision 46 TIGHTENED. A dead arm is admissible only if (f) the test reads an
    EXISTING variable of the function (present for its own purpose; assigned only by its initialiser) - never a newly
    invented flag such as `u8 debugMode = 0`; and (g) there is independent retail evidence of the dead code beyond the
    matched bytes (unreferenced frame words the arm's locals account for, a nop fingerprint, a pass trace ordinary code
    cannot explain, or a variant build with live code there). Reason: a round-118 lane made dungeon/func_800A1020 (2 -> 0) and
    slus/w_8005914C (1 -> 0) exact with an invented debugMode flag whose arms only steer priorities / register preferences;
    without (g) the decision would erase any pin. Both texts are HELD as evidence (root5 a round-118 lane/out). JP check
    (a round-118 lane): no live code at the arm positions in JP for any of the 5 rows examined - inconclusive for arms
    compiled out in both builds; JP frames are larger with more unreferenced bytes (80DE48EC: 44 vs 20), beyond the paired
    calibration range for 800CA184.
    EVIDENCE (r118, 2026-10-14, a round-118 lane REPORT.md): condition (g) for dungeon/func_80DE48EC is met independently -
    compiled at the JP-family compilers (stock 2.7.2 = genuine PsyQ 4.0 CC1PSX.EXE 0002; 2.6.3) the dead-arm family reproduces
    the JP build's frame size, the exact positions of its unreferenced frame bytes and its instruction ordering, which same-size
    padding does not (5 dead locals over the existing `result`: frame 112 / 48 orphan bytes = JP, masked distance 47 vs 76-120
    for no-arm/pad texts; an invented flag scores 55). The arm BODY remains a reconstruction. The same test CONTRADICTS o7's
    debugMode arm for dungeon/func_800A1020 (it creates a page register JP lacks) and gives no support for slus/w_8005914C;
    both texts are refused (ledger/hard_basket.jsonl).

47. **(r120, OWNER ruling 2026-10-14) main/func_80021848's computed goto is a genuine system-jump wrapper.** Retail is
    `lui v0,0x8041; addiu v0,-0x77A4; jr v0` -> 0x8040885C (0x280 below D_80408ADC; likely the RAM mirror of the kernel
    entry 0x8000885C); the neighbour restores ra from 0x8040922C. A jump to a fixed code address has no other C spelling,
    so `goto *(void *)(D_80408ADC - 0x280)` stays. It remains the one `computed_goto` L5 residue row, tracked, not a target.
48. **(r120, OWNER ruling 2026-10-14) A byte-verified real call is not tail-jump scaffolding.** L4 `tail_jump` (and the
    STATUS noreturn tail-call census / L5 `tail_call` residue) skip a (row, target) whose latest ledger/split_audit.jsonl
    record is byte_verified with observed_opcodes all `jal` and maspsx_fired == [] (tools/levels.py call_verified_index).
    A retail `j` or a fired jal->j rewrite still blocks. First rows: main/func_80019A10, func_800207D4, func_80020830
    (noreturn assert exit func_8007BEF0, the declaration is load-bearing: removing it costs 8-16 bytes) and
    dungeon/func_8127CD6C, func_8128ED6C (returning func_800A17D4 listed only by the family sibcall file). Evidence:
    r120_tailjump REPORT.md (r120 root3). Charter: "Ruling 2026-10-14".

49. **(r120, orchestrator, delegated) maspsx_dependent re-measured at the current recipes: 118 of 140 rows retired; the other 22 are genuine ASPSX 2.34.**
    The 09-25 causes (`_maybe_unfill_return_delay`, `_unfill_via_load_delay`, joint passes) were recorded when the
    rows sat at proxy cells (2.8.x / 2.9x); at today's cdk recipes 114 rows fire no maspsx pass and genuine ASPSX is
    retail-exact (74 with 0 differing / 0 masked words, 40 by the cell_retail_check masked-relocation clause).
    slus/code, code2, code7 fire only `_expand_smalldata_la` - the pass that MODELS genuine ASPSX's la expansion -
    and genuine ASPSX alone is retail-exact (0 masked), so they are not dependent either (a pass that reproduces
    genuine behaviour is not a dependence). dungeon/func_8197C800 (rodata-first module: its code symbol is func_8002401C, owner record 28 B) is stale too
    once measured as the scorer links it (genuine 2.67-2.86 retail-exact, 2 masked jump-table relocations).
    The 22 town rows on the `--aspsx-version=2.40`/2.34 dial (expand_li) are retail-exact (0 differing, 0 masked)
    under GENUINE Sony ASPSX 2.34 (PsyQ 3.5/3.6, byte-identical ASPSX.EXE, run under dosemu2); 2.21 matches 11/22,
    2.56+ misses by 1-6 words. Those TUs were assembled with the older SDK assembler: they retire once ASPSX 2.34 is
    a first-class genuine cell (evidence from a private lane (not published)).
    Evidence: docs/evidence/r120_mdep_stale.jsonl + r120_mdep_stale/ (receipts), study
    evidence from a private lane (not published) measurement evidence from a private lane (not published) SECOND LOOK: no.

50. **(r121, orchestrator, delegated) Twins rows land with their exact promotion record as baseline.** 1,909 twins
    rows have failing m2c first passes (raw/ is the genuine first pass and may not compile), which put them at level
    -1 and crashed gate_all. B3 patch 038 appends each row's exact promotion record as its baseline, the same treatment
    HEAD already gives the r120 rawfill rows. Evidence: evidence from a private lane (not published) SECOND LOOK: no.
51. **(r121, orchestrator, delegated) Both hardholds packages held.** They place town 0x5FF770 at load base 0x7FA17000
    ("proven") while the landed r121_remnants chain uses 0x7FA3A800 ("solved"); the remnants chain came first in B3,
    so hardholds stay out until the conflict is investigated. SECOND LOOK: yes (which base is right).
52. **(r121, orchestrator, delegated; reversed same day) Link-at-0 TOWN images are admitted as code in the existing
    `unrelocated-object-code-projection` class.** They are fully linked zero-base builds of town facility scenario
    scripts (older alternates of retail scene-table records 4/6/7), not objects or data; A and B already had proven
    rowbase records in this class. Rows carry runtime_placement unproven and a coverage_class tag so coverage can be
    reported with and without them. Evidence: evidence from a private lane (not published) SCENES.md. SECOND LOOK: no.
53. **(r121, OWNER ruling 2026-10-16) Land fast, gate once.** Backlog batches land with cheap checks only (patches,
    privacy scrub, unit, row_db, SLUS, regen); one full gate + certificate renewal runs after the backlog is in, and
    whatever it finds is fixed then. Temporary breakage is accepted over tracking many disjoint deliveries.
54. **(r121, orchestrator, delegated) SDK callee contracts: the donor's own declaration, else the PsyQ prototype.**
    Twins rows that call PsyQ SDK functions take the callee declaration from the donor row when it has one; otherwise
    the PsyQ library prototype, which is also the dominant matched declaration in the tree: `s32 rand(void)` (200 of 205
    matched rows: 127 prototyped + 73 old-style, 5 outliers) and `s32 rsin(s32)` (10 of 10). The r121_twins2 CONTINUE3
    survey found 37 bound / 23 conflicting / 311 with no header declaration. Evidence: r121_twins2 REPORT.md (CONTINUE3
    item 0), r121_sdk BRIEF.md. SECOND LOOK: no.
55. **(r121, OWNER ruling 2026-10-16) PsyQ SDK code is library code.** Bytes identified as a PsyQ library object are
    labelled "library code" in coverage and the byte-accounting census, not decompile targets, unless C for them already
    exists in the tree.
56. **(r121, orchestrator, delegated) Decision 51 resolved: town 0x5FF770 loads at 0x7FA17000.** The module header at
    file 0x5FF000 (6 sectors), the jal to 0x80016A4C that lands on a prologue only at 0x7FA17000, and the neighbouring
    records r121c2_5FF74C / r121o_5FF850 all agree with the hardholds base; the r121_remnants base 0x7FA3A800 landed in
    B3 was wrong. r121_nodonor delivery2_fix corrects the 6 rowbase records (and drops 6 NOMATCH splits, 3 load_base
    lines); the hardholds packages may be re-delivered on the corrected base. Evidence: r121_nodonor REPORT.md
    (placement pass). SECOND LOOK: no.
57. **(r121, OWNER rulings 2026-10-16) Byte-accounting census labels.** (a) Proven non-code without a format type
    (high-entropy content and bytes that cannot decode as gcc code, 31.2 MB at 04fdefa7d) is a terminal label
    "non-code, typing pending" under data/leftover; "unknown = 0" refers to the unresolved remainder (68 KB). Typing
    happens only where matched C reads the bytes or a loader is found. (b) Partial instances (a byte-exact copy of part
    of a C function, 690 KB) stay in label 1, proven code. (c) gcc-shaped spans without a reference (T4) or without a
    placed base (T5) are admitted as a separate, visible sub-tier "strongly code (shape only)" at their measured
    precision (1.0 on proven spans). Method and validation: evidence from a private lane (not published) SECOND LOOK: no.
58. **(r121, orchestrator, delegated) Census corrections land in existing ledger conventions; the explicit-parent
    revision mechanism is declined.** r121_census2 delivered 370 corrections (175 split data_segment view cuts /
    withdrawals, 195 coverage data_excluded cuts / withdrawals) through a new `revision_of_sha256` reader in
    tools/common.py and tools/gate/gate_read_cache.py. Review (evidence from a private lane (not published)):
    readers outside the helper see parent + revision (gate_all validate_view roster check fails on every main/town/
    dungeon window; coverage.py keeps the full-size exclusion, ~75 KB disagreement), and row writers (set_row_cfg,
    promote_honest) write back the effective view and break the chain. Splits are edited in place (row_db convention,
    as the nodonor fixups in B4/B5); coverage regions re-append the parent with `active:false` then the shortened
    record. Spot checks: every removed span is code (leaf / framed functions, stale-image code fragments); nothing loses
    a label. A real append-only revision layer would need its own tools lane converting every reader and writer.
    SECOND LOOK: no.
59. **(r121, OWNER rulings 2026-10-17) Link-list structure.** (a) The link-list gate tooling (LL0) is reviewed, then
    lands immediately before the consolidation gate, so one full gate proves B3-B8, sdk2 and the new tooling together.
    (b) Public tree top level by function: engine/ (SLUS), frontend/ (MAIN), town/, dungeon/, movie/; load images in
    link/ keep physical names (bank_fad000 ...) until their role is proven. (c) Disc leftovers live in a top-level
    leftovers/ area: gated byte-exact like everything else, outside the game totals, with a README per item.
    (d) raw/ m2c first passes: work towards removing them so the tree holds only the clean source; remove the copies'
    raw/ now if nothing still needs it and it does not impede the process, else as soon as the dependants are moved.
    Design: evidence from a private lane (not published) SECOND LOOK: no.
60. **(r121, OWNER rulings 2026-10-17) Plan to the clean tree.** (a) The taxonomy tree (LL7 layout by feature) is
    reviewed by the owner once LL1-LL6 are done (the TU set is fixed then); everything up to that point proceeds on
    delegated decisions. (b) Link lists are extended to cover each image completely, in address order: code TUs,
    data objects, padding and asset blobs, so `link/` is the byte map and the census can be derived from it. Data
    mapping follows the code migration. (c) The tree and git history hold no actual retail data, only the way to
    derive it from a copy the user supplies (offsets, sizes, types, extraction tools). (d) The history rewrite
    (filter-repo + force-push) happens after the repo cleanup, with owner confirmation at that point. (e) Model
    routing as standing guidelines: agent D 1-2 concurrent, agent E < 3, the agent client tiers at the orchestrator's discretion.
    (f) STANDING: git never holds binaries or asset data (retail bytes, retail-equal compiled objects, images,
    textures, audio, video); lane deliveries keep hashes and receipts only. (g) No releases for now: a plain source
    repo; the raw/ removal drops its release-archive step; a first release (e.g. 0.95) is decided later.
    SECOND LOOK: no.
61. **(r121, OWNER calibration answers 2026-10-17) Source tree and naming rules.** Guiding rule: readable, clean
    structure following good practice, except where evidence proves the original structure. (a) Dungeon actor/monster
    modules: named by monster once the bank-to-monster table is decoded; grouped by behaviour until then. (b) File
    names: proven Konami names kept exactly (lshop.c, c_server.c, sn_main.c ...); names we coin are plain short
    English. (c) Function names: snake_case English with no binary prefix (the directory gives the context); names must
    stay unique within what one link sees (SLUS plus each overlay binary). This replaces the camelCase rule in
    CONTRIBUTING.md; the 4,800 applied camelCase names are converted in one mechanical batch (names.tsv + apply_names;
    object bytes unchanged because ccproc keeps the address section names) landed with a gate after LL2. (d) Up to
    three directory levels, only where a directory would pass about 40 files. (e) Unplaceable modules stay in
    <binary>/unsorted/ with address names. (f) Headers: a separate include/ tree organised by shared concept (types,
    subsystem interfaces), not one header per .c; include/shared/ for cross-binary types (fits the type consolidation
    rulings). SECOND LOOK: no.
62. **(r121, delegated 2026-10-17) Lane receipts stay small in git.** A lane receipt over about 2 MB keeps a compact
    summary in docs/evidence/ (per row: id, function, offset, size, home address, recipe, template, window, source /
    raw / retail sha256, score class; windows; hold counts by reason) plus the full receipt's sha256 and size; the
    full receipt goes to the project evidence archive outside git. No tool reads these receipts (they are cited as
    text only); the gate's own per-window receipts are unaffected. Applied to r121_twins2 (65.0 MB -> 5.0 MB) and
    r121_sdk (9.5 MB -> 0.4 MB); later lanes slim at assembly. Clone size is dominated by history (ledger/sweeps,
    ledger/gate.jsonl rewritten every landing, old receipts): that is the repo-tidy archive step and the approved
    history rewrite, not this decision. SECOND LOOK: no.
63. **(r121, delegated 2026-10-17) Naming batch details under decision 61.** (a) Developer/script names with evidence
    of being original (125, e.g. CheckBuildBuildingLandNo, flgtst) keep their spelling; everything else converts to
    snake_case with the binary prefix dropped (4,670 converted, 3,773 prefixes dropped). (b) Global data names follow
    the same convention as functions (snake_case: gameWork -> game_work), types stay PascalCase, macros UPPER_SNAKE.
    (c) New agent C proposals land as "(medium)" after filtering (no `_copy_N`, no embedded addresses, no generic or
    truncated names); spot checks: 0 of 40 wrong after filtering, about 20% weak but accurate. (d) Collisions inside
    one link resolve by address order with existing names winning, suffix `_2`/`_3`. SECOND LOOK: no.
64. **(r121, delegated 2026-10-17) Placement baselines.** A link-list placement compiles the same object as its home
    TU (modulo address rebinding), so a placement without its own measurement adopts its home's exact proof as its
    decision-50 baseline line (139 r121_heur placements in B10), in line with the readers rule that a placement
    inherits its home's text facts and keeps its own gate fact. The landing gate still proves every placement window.
    SECOND LOOK: no.
65. **(r121, OWNER rulings 2026-10-18) Source tree shape for LL7.** Binary evidence (adjacency within and across
    images, section order, file-private state, names on the disc; lanes r121w_tu1-tu4) supports about 6,500-7,000
    compiler units with a physical floor near 3,200; of 410 private-state candidate merges 22 proved byte-exact. A
    few-hundred-file tree would invent TU boundaries. (a) Tree = the five subsystem roots + feature folders +
    behaviour file names (snake_case, no address or numeric suffix) + only PROVEN TU merges; no bank, selector, floor
    or address folders. (b) Native multi-function TUs inline their member fragments into the TU's single .c before
    publication (provenance kept in evidence); no private .inc files in the public tree. (c) Large folders split into
    behaviour subfolders where evidence supports the grouping. (d) Monster variant folders keep the provisional labels
    beldo, beldo_large, beldo_old, kewne, kewne_uncached until loader evidence gives better ones. (e) Colliding proven
    Konami file names keep their exact spelling in separate small provenance namespaces (card/c_server.c vs
    libcard/c_server.c; devkit sn_main.c / flgtst.c), applied only once a complete TU supports the name.
66. **(r121, OWNER ruling 2026-10-19) Unrecoverable details.** When retail bytes prove a structure (e.g. a switch
    with an extra case label) but not one of its values (several values give identical bytes), the source keeps the
    proven structure with an in-range value and a one-line comment saying the value is unrecoverable and which range
    is byte-equivalent; a spelling known not to be original (a goto) is not preferred over it. Every case is recorded
    in ledger/unrecoverable_details.jsonl; before landing, evidence that names the value (other switches on the same
    variable, command/ID tables) is searched and used when found. First case: w_8005552C.
67. **(r121, OWNER rulings 2026-10-19) Public repository.** (a) The existing public repository stays public; no
    pushes until the clean release. (b) Release = history rewrite with git filter-repo (drop ledger history churn,
    sweeps, agents, binaries/objects/retail dumps, retail hex in evidence, raw/) and a force-push to the same
    repository, after a fresh clone plus the disc builds MATCH; old objects may remain reachable on the host.
    (c) Initialised game data written as C (src D_*.c tables) is source and stays; "no retail data in git" covers
    binary dumps, assets (graphics, audio, video), object files and hex blobs in evidence or receipts.
68. **(r121, OWNER rulings + delegated calls 2026-10-19) Final tree confirmation for LL7.** Owner: (a) LL7 runs now on
    the tree_final lane output (tree.tsv); unmerged copies keep interim suffixes (dungeon `_slot_<a-g>` 424 TUs /
    92 stems, town module-copy `_b/_c` 29 families) listed in review_low.tsv; later dedupe deletes copy files (they become
    placements) without re-moving the tree. (b) town/scene keeps domain sub-bins where evidence exists (event, flags,
    money, service, dialogue, resource, hooks, object, motion ...); the 721 without a behaviour word stay flat in
    town/scene/ until script/event evidence sorts them (no module-number folders). (c) The 140 one-word padding /
    overlay-header / entry-point data TUs become link-list entries (decision 60b) and leave src/. (d) leftovers/ only
    receives code proven unreachable (call graph from entry points + dispatch tables), with the proof; town/devkit,
    card_dev_* and empty hooks stay in place until then. Delegated (orchestrator): keyword sub-buckets with >= 5 files
    stay (behaviour token evidence); entry_/runtime_ prefixes, numeric ids (opcode/script/callback ids) and long names
    stay, marked low; engine folder clean-up and dungeon/floor -> dungeon/level accepted; Konami file names wait for a
    complete TU; headers stay per collector until type consolidation (61f).

69. **(r121, delegated 2026-10-20) Typed-field recovery names (types_design owner review list).** Field and type
    names are byte-neutral (D0 rename proofs), so they are decided on evidence under the delegated-decisions rule and stay
    cheap to change if the owner prefers others. (A) `SpriteFrameState` (kept; the object behind the node's sprite
    pointer): +0x0C `color` (union `word` / r,g,b,code), +0x10 `tpage_abr`, +0x12 `clut`, +0x16/18/1A `angle_x/y/z`,
    +0x1C/1E `scale_x/scale_y`; +0x08 keeps `source` (the projection walks it as a command list: medium evidence only);
    +0x20/22 stay `unk_20/unk_22` (1-3 readers). `ONE` (4096) is the libgte constant and may be used for fixed-point
    one. (B) `ObjectNodeHeader`: +0x08 `position`, +0x0C `sprite`, +0x10 `update` (view authors already used these
    names 104/107/97 times). (C) New `ObjectPosition` (0x18 bytes, pointee of `position`): `Fixed1616 x, y, z`, then
    `velocity_x/y/z` (medium; views call them velocityX/Y/Z). (D) `Rec_D_80082E80` record views fold into
    `SpriteFrameState` (same field layout over 582 functions). Every rewrite is proven by complete-TU object identity;
    a site whose bytes change keeps its old spelling and is ledgered in `ledger/fields.jsonl` with the mechanism
    (gcc 2.x MEM_IN_STRUCT_P scheduling). Design, rules and census: lane types_design (RULES.md, PLAN.md).

70. **(r121, OWNER 2026-10-20) Two texts of one function: the whole-module text is canonical.** Where a function has a
    standalone row file and a module-TU copy that are both byte-exact (src/dungeon/native_candidates/1960800 and
    183a800: 21 functions of two native overlay modules), the module copy is the source: a module is loaded and relocated
    as one unit, so its original was one .c file with shared declarations, and only the module copies agree with each
    other (callback prototypes take the 3 arguments their callers pass; row copies declare 1). The module text is inlined
    into its wrapper (advance_object_spawning_displays_high.c, render_textured_effect_parts.c), rows point at their spans
    with the per-row compile proof used for T1, the 21 row files and native_candidates/ are deleted, and the residue
    (empty comment stubs, unused M2C_FIELD, duplicate prototypes, M2C_UNK) is cleaned with object identity. The two data
    includes (ovl_19c088c_data.c, ovmovie_libpress_storage.c) are inlined in place: their position sets the table
    addresses. libpress stays one SDK file under movie/playback.

71. **(r121, OWNER 2026-10-20) L4 without certificates; the make build is the landing proof.** `make check` against
    the disc (every image, every recipe, every placed switch table's contents; genuine ASPSX) replaces gate_all + module
    certificates as the landing proof (owner: "the biggest proof is the byte matching"). A row is L4 when its bytes are
    proven in a checked image (current `build/check.json`; a stale or missing image proof fails accounting), it belongs
    to a registered module, and that module consumes a shared header; zero pins, zero tail jumps and the lower-level and
    compiler/fidelity predicates still apply. L5's residue tests are unchanged. No module certificate or reviewed
    placement is required. Dual proof on one tree (91579eeeb + build3): make check 1,490/1,490 images MATCH and the full
    window gate 3,197/3,197 MATCH, rows covered identical both ways (20,548 = 20,548); a negative suite shows make check
    fails every mutation it should (tampered image/object, stale relink, header edits incl. old mtimes, switch-table
    swap, linker-catalog and symbol-address edits, edits inside inlined spans). Same-tree levels under the two rules:
    601 rows differ, exactly the rule's classes - 279 overlay + 95 SLUS rows promoted (modules never certified), 158
    placement rows promoted, 4 SLUS rows promoted (invalid legacy certificate), 65 demoted (module consumes no shared
    header - real missing structure). Certificates are retired (the final 227 renewals were not landed);
    `tools/levels.py --legacy-certificates` keeps the old rule for comparison only. Landings use tools/land_make.sh
    (cold build + genuine ASPSX by default, no-new-debt scan, unit step); docs/BUILD.md.

72. **(r121, OWNER 2026-10-20) Original source files from the bytes.** Rows are merged into the source files they came
    from, every merge proven by complete-TU object identity and the build.
    (a) Decisive evidence: functions that load the same anonymous string literal are one file, with everything between
    them in text order (gcc 2.7 shares identical literals only within a TU); identical literal text at two addresses is
    two files; nonzero .rdata alignment fill marks the end of a file's .rdata (inside a file the fill is zero). Caveat
    checked per span: a named const char[] global shared across files. Link order is alphabetical by file name in every
    image with two or more named anchors and is used to order and name files.
    (b) Beyond proven spans, files may be grouped from inferred evidence (contiguous text, one compiler recipe, call
    locality, private data, alphabetical order consistent with the anchors). Every merged file's header comment states
    its evidence level: "proven (string literals)" or "inferred (adjacency/recipe/locality)", with the evidence ids.
    (c) A proven file with mixed registered per-row compiler cells gets ONE recipe: the one under which the merged file
    compiles byte-identical; the per-row attributions it replaces were artefacts (a file has one compiler).
    (d) Conflicting declarations inside a merged file are fixed to one true prototype (a real file could not hold both);
    block-scope externs are only a tracked interim.
    (e) A goto that a merge moves (not adds) is acceptable; the goto lanes keep the row.
    (f) A complete file owns its .rdata pool as real C literals instead of retail imports, file by file, proven by the build.
    (g) In-image placement copies become their own home rows (per-file static copies) ONLY where the literal evidence
    proves the copy belongs to that file; otherwise LL4 placements stand.
    Tools: tools/tu/{tu_evidence,boundary_map,tu_merge}.py (lanes an automated lane/agent_tu6).
    (h) (delegated 2026-10-20, an automated lane) Inferred grouping as built: tools/tu/infer_groups.py cuts on any non-bank image
    that places a neighbour next to a different function, joins on call locality / private data / private rodata /
    always-together short blocks; dungeon banks are treated as template files (bank order is only a weak cut);
    compiler cells are only a weak cut. Inferred-strong groups merge now (Psy-Q library holdout precision 0.94, 0 false
    joins against proven cuts); inferred-weak groups (0.87) wait for a sampled review after the strong batches land.
    A proven literal span that straddles existing modules folds them into one file. Data ownership: a module may own
    and import data from its own image's proven .rdata/.data region (load region widened over it); 2.6.3-G0 is a
    module recipe (c_server.c proves it under genuine ASPSX).

73. **(r121, OWNER 2026-10-21) EntityRec split into the records the object system allocates.** An object is a 0x20-byte
    ObjectNodeHeader plus a callback-specific body; the node's +0x08 and +0x0C slots point at separate records. Shared
    types in include/shared/entity.h: ObjectPosition (0x18: Fixed1616 x, y, z, int velocity_x/y/z; the record behind
    node +0x08, D_80083780), ActorRecord (0xBC: the pooled actor body of a flags-0x112 node, also the player's prefix)
    and PlayerRecord (0x12C: ActorRecord actor + the static player's tail). (a) Retyping is by type-flow component: a
    variable, parameter (definition and every prototype), cast, global, struct field or function-pointer slot changes
    together with everything it is assigned/passed/compared to, only when the component has an anchor, a node-slot
    load or a proven entity kind and every member it touches fits; otherwise the component keeps EntityRec with a
    recorded reason (lane an automated lane: 852 components / 9,529 sites applied, 2,567 held). (b) D_800814A8 / D_800E3D7C
    are ActorRecord *; player-only fields are spelled ((PlayerRecord *)p)->field (41 sites) - the cast marks "this is
    the player specifically" (owner). (c) EntityRec remains only as the documented legacy view for held users; new code
    must not use it. (d) Actor +0x24/+0x25 is MP, not a food meter: the stat panel prints it under HP with the next
    icon glyph, spells spend a per-spell cost table, feeding refills it by the species' like/dislike, at 0 the monster
    stops its special behaviour, the player has none. Names: mp_fraction, mp, max_mp (+0x66); spend_actor_mp,
    feed_actor_restore_mp ("food meter" was a naming-lane guess). (e) Relinked copies keep their spellings only until
    they become link-list placements (lane placement places them; that step clears the 22 implicit conversions and
    renames unk_58 previous_actor_header). (f) Proof: complete-TU identity (raw, canonical assembly, canonical object)
    for every consumer; two unedited SLUS TUs differ only in `.extern D_80083780, 300 -> 24` with objects equal (-G8);
    SLUS SHA-1 and make check MATCH.
74. **(r121, OWNER 2026-10-21) Headers: one owning header per src folder.** (a) Function prototypes live in one
    owning header per src directory, include/<subsystem>/<feature>.h (mirroring src/, decision 61(f) "subsystem
    interfaces"), holding the definition's own prototype; related functions are grouped like the original team's
    subsystem headers, not one header per original .c file. A .c includes its own folder header and the owning header
    of every function it calls instead of local extern lines; owning headers include only shared type headers
    (include/shared, include/records, common.h, m2c_compat.h). (b) Library functions with no C definition (Psy-Q SDK /
    SLUS library) get our own declarations in include/sdk/<lib>.h: signatures matching the SDK prototypes the game uses,
    only functions the game calls, no SDK header text, comments or macros copied. Each such header says it is a
    stand-in for the copyrighted SDK header, which is not distributed here, and that builders who own the SDK can
    replace it. (c) Data externs: one declaration per symbol in the owning folder header of its C definition;
    retail-imported symbols without a C definition go in a per-image data header; applied after the data-name lane so
    headers carry final names. (d) Every rewrite is proven by complete-TU object identity; a declaration whose
    prototype changes caller bytes or does not compile stays local and is ledgered with its mechanism (holds.tsv).
75. **(r121, OWNER 2026-10-21) Copies become placements; shared code is one file.** A relinked copy of a function (the
    same C at another address, in the same or another image) is removed and its image links the home file instead
    (link-list placement), proven byte-exact per image. (A) Placements may cross containers (town <- main, dungeon <-
    town, ...): overlays were separately linked programs, so one shared source file (actions, logic, utilities used
    by several areas) linked into each overlay that needs it is the plausible original; a later step may move homes
    used by 2+ containers into a common folder. (B) When two references in the home object need the same destination
    address, linklist.rebind_object merges them (definitions never merge; existing placements produce identical
    commands). (C) An image's rowbase is proven by its load record + at least one absolute internal reference + every
    row inside linking at foff+delta + matching windows; such rowbase may be written as gap records (existing records
    untouched). (D) Placements live in the enclosing view; entries may move between same-delta views when every
    reference resolves exactly as before. Lane placement: 349 copies placed (228 within a container, including all 45
    decision-73 copies, and 121 across containers from 11 home files), 98 placements re-homed; 56 copies held with
    their reason (no load image covers the address, home owns .rodata tables, bytes differ, jump-table naming).
