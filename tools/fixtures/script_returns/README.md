This decoded census contains the value-returning call sites of the scripts: one
row each in `sites.tsv`, from the town, the resident executable and the dungeon.
The table retains the original identity and v15 flow evidence. Its historical return-type columns are not
trusted: the checker looks up the current registered C definitions, including
retained native fragments and their complete module owners.

Run from the repository root:

```sh
python3 tools/check_script_returns.py \
  --sites tools/fixtures/script_returns/sites.tsv \
  --services tools/fixtures/script_returns/services.tsv \
  --holds tools/fixtures/script_returns/holds.tsv
python3 -m unittest discover -s tools/tests -p test_script_returns.py -v
```

Every confirmed void callee fails, including one listed in the holds file.
Unresolved native identities and service targets need an exact site/candidate
hold with evidence. New sites, changed identities and stale holds fail. Polls
consume a result intrinsically; ignored call results and opcode 0x26 do not.
Service identities are from the captured town service table, not a claim that
all module states use the same table. The supplied m47 polls remain unresolved.

This is a regression check for a decoded census, not an exhaustive dungeon
scan. To extend coverage, regenerate the decoded table with the script decoder
and loader map, resolve new callees against their loading images, then run the
same check. Preserve unresolved cases with evidence; do not suppress confirmed
void returns. The decoder and runtime state captures are separate inputs and
are not supplied by this fixture. Identity names follow the current definition
at the entry of each row's home, and a town site whose scene image is pinned by
the scene loader resolves to that image's own entry, never to another image's
function at the same address. The 24 holds are 6 ambiguous native sites (one
dungeon address whose loading bank is inferred, not pinned) and 18 unresolved
service polls.
