"""Link lists: one TU, many placements (v0, decision 59), whole-image byte maps (v1, decision 60b).

v1 keeps the code entry shape and adds metadata intervals. validate_image + coverage require exact tiling,
conserved census labels and non-cyclic load-image references. Only code entries enter the placement indices;
all existing build and rebinding callers consequently ignore metadata. See docs/LINK_LISTS.md.

config/link/<container>/<image>.json describes ONE load image (a bank / floor slot / scene image):

    {"schema": "azure-clean.linklist.v0", "image": "dungeon/bank_fad000", "container": "dungeon",
     "foff": "0xFAD000", "size": "0x6000", "vma": "0x8016A800", "layout": "bank_fa7000_family",
     "evidence": "...", "symbols": {},
     "entries": [{"row": "dungeon/func_80F90664", "tu": "src/dungeon/func_80F8A664.c",
                  "home": "dungeon/func_80F8A664", "foff": "0xFB0664", "vma": "0x8016DE64", "size": 56,
                  "bindings": {}}]}

An entry places the TU of its `home` row at `vma` inside this image. The TU's object spells every symbol by its
HOME address name (func_/D_<addr in the home image>; tools/ccproc.py turns names.tsv aliases back into those), so
a placement is resolved by ADDRESS, never by a readable name (`binding` lists the rules). A rename in
config/names.tsv or in the TU therefore cannot change what a placement links to. The home row is itself an entry
of its own image's link list and compiles without rebinding.

The window gate (overlay_local_gate.compile_c_segments) compiles the TU for the placement's segment, rewrites the
object's symbols with objcopy (`rebind_object`), and the unchanged mini-link + window compare proves the bytes at
that address. tools/lanes/proof_receipts.window_inputs binds the TU (through source_layout's `source_row`
redirection) and the link-list files that decide the placement's symbols (`window_files`).

With no config/link/ directory every function here is inert: no placement, no rebinding, no extra inputs.
"""
from __future__ import annotations
import hashlib, importlib.util, json, re, struct, subprocess
from functools import lru_cache
from pathlib import Path

SCHEMA = "azure-clean.linklist.v0"
MAP_SCHEMA = "azure-clean.linklist.v1"
CENSUS_LABELS = ("proven_code", "library_code", "strongly_code", "proven_data",
                 "noncode_typing_pending", "padding_leftover", "unknown")
RETAIL_TEXT = "Imported retail text"
ADDR = re.compile(r"^(func|D)_([0-9A-F]{8})$")
OBJCOPY = "mipsel-linux-gnu-objcopy"
NM = "mipsel-linux-gnu-nm"
ENTRY_KEYS = {"row", "tu", "home", "foff", "vma", "size"}
ENTRY_OPTIONAL = {"bindings", "evidence", "body_offset"}
IMAGE_KEYS = {"schema", "image", "container", "foff", "size", "vma", "entries"}
IMAGE_OPTIONAL = {"layout", "evidence", "symbols", "load_evidence"}


def is_code(entry):
    """Only the unchanged v0 TU shape participates in compilation and rebinding."""
    return "kind" not in entry


def census_label(entry):
    if is_code(entry):
        return "proven_code"
    kind = entry["kind"]
    if kind in ("asset", "code_region"):
        return entry["census_label"]
    if kind == "data":
        return "noncode_typing_pending" if entry["type"] == "typing pending" else "proven_data"
    return {"padding": "padding_leftover", "leftover": "padding_leftover", "unresolved": "unknown"}[kind]


def _totals(value):
    if not isinstance(value, dict) or set(value) - set(CENSUS_LABELS):
        raise ValueError("invalid census totals")
    out = {k: value.get(k, 0) for k in CENSUS_LABELS}
    if any(type(v) is not int or v < 0 for v in out.values()):
        raise ValueError("census totals must be nonnegative integer byte counts")
    return out


def _metadata(raw):
    common = {"kind", "foff", "size", "evidence"}
    extra = {"data": {"type"}, "padding": set(), "leftover": {"reason"}, "unresolved": set(),
             "asset": {"format", "sha256", "extractor", "census_label"}, "code_region": {"census_label"},
             "image": {"ref"}}
    kind = raw.get("kind")
    optional = {"vma", "hash_size"} | ({"sha256", "extractor", "symbols"} if kind in ("data", "padding") else set())
    if kind not in extra or not common | extra[kind] <= set(raw) or set(raw) - common - extra[kind] - optional:
        raise ValueError("link list metadata entry keys: " + str(kind))
    for k in (common | extra[kind]) - {"foff", "size"}:
        if not isinstance(raw[k], str) or not raw[k].strip():
            raise ValueError("metadata field must be nonempty text: " + k)
    emitted = kind in ("data", "padding") and bool(set(raw) & {"sha256", "extractor", "symbols"})
    if emitted:
        if not {"sha256", "extractor", "symbols"} <= set(raw):
            raise ValueError("emitted data/padding needs sha256, extractor and symbols")
        text = kind == "data" and raw["type"] == RETAIL_TEXT
        size = num(raw["size"])
        if num(raw["foff"]) % 4 or size % 4 or (not text and size != 4):
            raise ValueError("emitted data must be word aligned; only retail text may span words")
        symbols = raw["symbols"]
        if (not isinstance(symbols, dict) or not symbols
                or any(not isinstance(k, str) or not ADDR.fullmatch(k)
                       or num(v) != int(k.split('_')[1], 16) for k, v in symbols.items())
                or len({num(v) for v in symbols.values()}) != 1):
            raise ValueError("emitted symbols must bind canonical address identities")
        if text and (len(symbols) != 1 or not next(iter(symbols)).startswith("D_")):
            raise ValueError("retail text needs one canonical data symbol")
    elif kind != "asset" and set(raw) & {"sha256", "extractor", "symbols"}:
        raise ValueError("extraction fields require asset or emitted data/padding")
    if kind == "asset" or emitted:
        if not isinstance(raw["sha256"], str) or not re.fullmatch(r"[0-9a-f]{64}", raw["sha256"]):
            raise ValueError("invalid asset sha256")
        if raw["extractor"] != "container-slice-v1":
            raise ValueError("unknown asset extractor: " + raw["extractor"])
        size = num(raw["size"])
        if size < 16:
            if type(raw.get("hash_size")) is not int or raw["hash_size"] != 16:
                raise ValueError("short extraction hash must cover sixteen bytes")
        elif "hash_size" in raw:
            raise ValueError("expanded extraction hash is only valid for short entries")
        if kind == "asset" and raw["census_label"] not in ("proven_data", "noncode_typing_pending"):
            raise ValueError("asset must retain a non-code census label")
    elif "hash_size" in raw:
        raise ValueError("expanded hash requires a disc extractor")
    if kind == "code_region" and raw["census_label"] not in CENSUS_LABELS[:3]:
        raise ValueError("code_region must retain a code census label")


def validate_image(doc, path="<image>"):
    """Validate one document without requiring its references/homes to be loaded yet."""
    whole = doc.get("schema") == MAP_SCHEMA
    if doc.get("schema") not in (SCHEMA, MAP_SCHEMA):
        raise ValueError("unknown link list schema: " + str(path))
    required = IMAGE_KEYS | ({"census"} if whole else set())
    optional = IMAGE_OPTIONAL | ({"provenance"} if whole else set())
    if not required <= set(doc) or set(doc) - required - optional:
        raise ValueError("link list image keys: " + str(path))
    if whole and (not isinstance(doc["image"], str) or not re.fullmatch(r"[a-z][a-z0-9_]*/[A-Za-z0-9_]+", doc["image"])):
        raise ValueError("invalid byte map image id")
    if whole and "provenance" in doc:
        provenance = doc["provenance"]
        if not isinstance(provenance, dict) or set(provenance) != {"labels_sha256", "coverage_sha256", "source"}:
            raise ValueError("byte map provenance keys")
        if any(not isinstance(provenance[k], str) or not re.fullmatch(r"[0-9a-f]{64}", provenance[k])
               for k in ("labels_sha256", "coverage_sha256")) or not isinstance(provenance["source"], str) or not provenance["source"].strip():
            raise ValueError("invalid byte map provenance")
    if "load_evidence" in doc:
        proof = doc["load_evidence"]
        if (not isinstance(proof, dict) or set(proof) != {"path", "record_sha256"}
                or proof["path"] != "ledger/instance_load_regions.jsonl"
                or not isinstance(proof["record_sha256"], str)
                or not re.fullmatch(r"[0-9a-f]{64}", proof["record_sha256"])):
            raise ValueError("invalid image load_evidence")
    img = dict(doc, foff=num(doc["foff"]), size=num(doc["size"]),
               vma=None if whole and doc["vma"] is None else num(doc["vma"]), path=str(path),
               symbols=_addr_map(doc.get("symbols"), "image symbols"))
    if img["foff"] < 0 or img["size"] <= 0:
        raise ValueError("empty image or negative image offset: " + str(path))
    if not isinstance(doc["entries"], list):
        raise ValueError("entries must be a list")
    last, entries = img["foff"], []
    for raw in doc["entries"]:
        code = is_code(raw)
        if code:
            if not ENTRY_KEYS <= set(raw) or set(raw) - ENTRY_KEYS - ENTRY_OPTIONAL:
                raise ValueError("link list entry keys: %s in %s" % (raw.get("row"), path))
        elif not whole:
            raise ValueError("metadata requires linklist.v1")
        else:
            _metadata(raw)
        e = dict(raw, foff=num(raw["foff"]), size=num(raw["size"]), image=img["image"], container=img["container"])
        name = raw.get("row", raw.get("kind"))
        if e["size"] <= 0 or not img["foff"] <= e["foff"] < e["foff"] + e["size"] <= img["foff"] + img["size"]:
            raise ValueError("entry outside its image: " + str(name))
        if e.get('type') == RETAIL_TEXT and (img['vma'] is None or not e.get('extractor')):
            raise ValueError('retail text needs a disc extractor and a load address')
        if raw.get('kind') in ('data', 'padding') and raw.get('extractor') and img['vma'] is not None:
            expected = img['vma'] + e['foff'] - img['foff']
            if any(num(v) != expected for v in raw['symbols'].values()):
                raise ValueError('emitted symbol disagrees with image load address')
        if code or "vma" in raw:
            e["vma"] = num(raw["vma"])
            if img["vma"] is None or e["vma"] - img["vma"] != e["foff"] - img["foff"]:
                raise ValueError("entry vma is not image vma + offset: " + str(name))
        if e["foff"] < last:
            raise ValueError("entries out of order or overlapping in %s at %s" % (img["image"], name))
        if whole and e["foff"] != last:
            raise ValueError("byte map gap in %s at 0x%X" % (img["image"], last))
        last = e["foff"] + e["size"]
        if code:
            e["bindings"] = _addr_map(raw.get("bindings"), "entry bindings")
            if "body_offset" in raw:
                # A home whose registered extent begins with a data prefix it keeps owning (a module member
                # with body_offset): its copies place only the function body that follows the prefix.
                bo = raw["body_offset"]
                if (type(bo) is not int or bo <= 0 or bo % 4 or bo >= e["size"]
                        or raw["row"] != raw["home"]):
                    raise ValueError("body_offset must be a positive word offset inside a home entry: " + str(name))
        entries.append(e)
    if whole:
        if last != img["foff"] + img["size"]:
            raise ValueError("byte map trailing gap in " + img["image"])
        img["census"] = _totals(doc["census"])
    img["entries"] = entries
    return img


def coverage(images):
    """Prove exact per-image tiling (in validate_image), reference extents and census conservation.

    File-only container images may reference load images; references carry no duplicate TU and no invented VMA.
    The recursive walk counts each referenced byte once and rejects cycles, stale totals and v0 children.
    """
    done, active = {}, set()
    def visit(img):
        key = img["image"]
        if key in active:
            raise ValueError("byte map image reference cycle: " + key)
        if key in done:
            return done[key]
        if img["schema"] != MAP_SCHEMA:
            raise ValueError("byte map reference needs a whole-image v1 child: " + key)
        active.add(key)
        totals = dict.fromkeys(CENSUS_LABELS, 0)
        for e in img["entries"]:
            if e.get("kind") == "image":
                child = images.get(e["ref"])
                if child is None or (child["container"], child["foff"], child["size"]) != (img["container"], e["foff"], e["size"]):
                    raise ValueError("byte map image reference extent/container differs: " + e["ref"])
                for k, v in visit(child).items():
                    totals[k] += v
            else:
                totals[census_label(e)] += e["size"]
        active.remove(key)
        if totals != img["census"] or sum(totals.values()) != img["size"]:
            raise ValueError("byte map census totals differ: " + key)
        done[key] = totals
        return totals
    for img in images.values():
        if img["schema"] == MAP_SCHEMA:
            visit(img)
    return done


def num(v):
    if isinstance(v, bool):
        raise ValueError("not an address: " + repr(v))
    return int(v) if isinstance(v, int) else int(str(v), 0)


def family(container):
    return "dungeon" if container == "dungeon_engine" else container


def link_dir(root):
    return Path(root) / "config" / "link"


def files(root):
    d = link_dir(root)
    if not d.is_dir():
        return []
    return sorted(p for x in d.iterdir() if x.is_dir() for p in x.glob("*.json"))


def _stamp(paths):
    out = []
    for p in paths:
        s = p.stat()
        out.append((str(p), s.st_ino, s.st_mtime_ns, s.st_ctime_ns, s.st_size))
    return tuple(out)


def _addr_map(value, what):
    if value is None:
        return {}
    if not isinstance(value, dict):
        raise ValueError(what + " must be an object")
    return {num(k): num(v) for k, v in value.items()}


@lru_cache(maxsize=8)
def _load(stamp):
    images, by_place, by_row = {}, {}, {}
    for path, *_ in stamp:
        doc = json.loads(Path(path).read_text())
        if doc["container"] != Path(path).parent.name or not doc["image"].startswith(doc["container"] + "/"):
            raise ValueError("link list lives outside its container directory: " + path)
        img = validate_image(doc, path)
        if img["image"] in images:
            raise ValueError("duplicate image " + img["image"])
        images[img["image"]] = img
        for e in img["entries"]:
            if not is_code(e):
                continue
            if family(e["row"].split("/", 1)[0]) != doc["container"]:
                raise ValueError("entry row belongs to another container: " + e["row"])
            key = (doc["container"], e["foff"])
            if key in by_place or e["row"] in by_row:
                raise ValueError("placement listed twice: " + e["row"])
            by_place[key] = e
            by_row[e["row"]] = e
    coverage(images)
    for e in by_row.values():
        if e["home"] not in by_row:
            raise ValueError("home row is not placed in any link list: " + e["home"])
        h = by_row[e["home"]]
        if h["home"] != h["row"] or h["tu"] != e["tu"]:
            raise ValueError("home entry must be its own home and share the TU: " + e["row"])
        if e is not h and (h["size"] - h.get("body_offset", 0)) != e["size"]:
            raise ValueError("placement size differs from its home: " + e["row"])
        if e is h and e["bindings"]:
            raise ValueError("a home entry takes no bindings: " + e["row"])
    # rule 3 table: image -> home vma -> [(home image, vma of that TU's placement in this image)]
    local = {}
    for e in by_row.values():
        h = by_row[e["home"]]
        if e is not h:
            local.setdefault(e["image"], {}).setdefault(h["vma"] + h.get("body_offset", 0), []).append((h["image"], e["vma"]))
    return images, by_place, by_row, local


def load(root):
    """(images, {(container, foff): entry}, {row id: entry}, rule-3 table) over EVERY link list (a placement's
    home may live in another container's lists); four empty maps without config/link/."""
    return _load(_stamp(files(root)))


def placement(root, container, foff, row=None):
    """The link-list entry placing a TU at (container, foff), or None for an own-file row. `row` (the segment's
    registered row id) must be the entry's row: a list naming another row at this span is refused."""
    e = load(root)[1].get((family(container), foff))
    if e is not None and row is not None and e["row"] != row:
        raise ValueError("link list entry at %s 0x%X names %s, the segment is %s" % (container, foff, e["row"], row))
    return e


def is_placement(root, row_id):
    e = load(root)[2].get(row_id)
    return e is not None and e["home"] != row_id


def _inside(img, address):
    return img["vma"] <= address < img["vma"] + img["size"]


def binding(root, entry, address, *, home_image=None):
    """Linker semantics for one placement, by address (first rule that applies):
    1. the TU's own entry point -> this placement's vma
    2. entry.bindings (per-placement override, evidence-backed)
    3. a symbol whose home row is ALSO placed in this image -> that placement (local definition wins); a symbol
       inside the TU's home image means that image's row, any other address must be unambiguous
    4. both images carry the same `layout` tag (same-layout copies, e.g. the banks of one bank family) and the
       symbol lies in the home image -> shifted by the image delta
    5. image.symbols (per-image map, e.g. the image's own data objects)
    6. unchanged (resident: SLUS / the engine build this image links against)"""
    return _binding(load(root), entry, address, home_image)


def _binding(tables, entry, address, home_image=None):
    """Same address rules over one validator's already observed link census."""
    images, _, by_row, local = tables
    home = by_row[entry["home"]]
    if entry["row"] == home["row"]:
        return address
    if address == home["vma"] + home.get("body_offset", 0):
        return entry["vma"]
    if address in entry["bindings"]:
        return entry["bindings"][address]
    img, himg = images[entry["image"]], images[home_image or home["image"]]
    hits = local.get(entry["image"], {}).get(address, [])
    if _inside(himg, address):
        hits = [h for h in hits if h[0] == himg["image"]]
    if len(hits) > 1:
        raise ValueError("link list %s: address 0x%08X is the home of %d TUs placed here; bind it explicitly in %s"
                         % (img["image"], address, len(hits), entry["row"]))
    if hits:
        return hits[0][1]
    if img.get("layout") and img.get("layout") == himg.get("layout") and _inside(himg, address):
        return address + (img["vma"] - himg["vma"])
    return img["symbols"].get(address, address)


def rebind_object(root, entry, obj, log=None):
    """Rewrite the TU object's home-address symbols to this placement's addresses (in place)."""
    by_row = load(root)[2]
    if entry["row"] == by_row[entry["home"]]["row"]:
        return {}
    out = subprocess.run([NM, str(obj)], capture_output=True, text=True, check=True).stdout
    names = {l.split()[-1] for l in out.splitlines() if l.split()}
    renames = {}
    for n in sorted(names):
        m = ADDR.match(n)
        if not m:
            continue
        new = "%s_%08X" % (m.group(1), binding(root, entry, int(m.group(2), 16)))
        if new != n:
            renames[n] = new
    if log is not None:
        Path(log).write_text("".join("%s -> %s\n" % kv for kv in sorted(renames.items())))
    if not renames:
        return {}
    # Several home REFERENCES may bind to one destination address (the destination keeps one table where
    # the home kept two, placement): those undefined symbols merge into one name, applied in successive
    # objcopy passes (objcopy refuses two redefinitions onto one target in a single call). The link
    # resolves every reference by address, so the merge is exact. A definition never merges.
    undefined = {l.split()[-1] for l in out.splitlines() if len(l.split()) == 2 and l.split()[0] == "U"}
    groups = {}
    for o, n in renames.items():
        groups.setdefault(n, []).append(o)
    clash = set(renames.values()) & (names - set(renames))
    if (any(len(v) > 1 and not set(v) <= undefined for v in groups.values())
            or not clash <= undefined or any(not set(groups[n]) <= undefined for n in clash)):
        raise SystemExit("link list %s: rebinding of %s collides with an existing symbol" % (entry["image"], entry["row"]))
    _redefine(obj, renames)
    return renames


def _redefine(obj, renames):
    """Apply symbol renames in objcopy passes (one redefinition per target name per pass)."""
    pending, passes = dict(renames), []
    while pending:
        batch = {}
        for o, n in list(pending.items()):
            if n not in batch.values():
                batch[o] = n
                del pending[o]
        passes.append(batch)
    for batch in passes:
        args = [OBJCOPY]
        for o, n in batch.items():
            args += ["--redefine-sym", o + "=" + n, "--rename-section", ".text." + o + "=.text." + n,
                     "--rename-section", ".rel.text." + o + "=.rel.text." + n]
        subprocess.run(args + [str(obj)], check=True, capture_output=True, text=True)


# ---------------------------------------------------------------------------------------------------------------
# Same-image copy links (owner ruling 11-02): a HOME unit that calls a function by its own name links to that
# function's placed copy in the caller's load image, as each original overlay was linked with its own copy.
#
# config/link/copy_links.json is the opt-in record (captured into the link graph's `tus` table by
# tools/link/graph.py).  It is keyed by the caller's row id (the graph TU identity) and lists, per home symbol the
# caller's object references, the copy symbol the rule must produce (a witness: a link-list change that moves the
# copy or makes it ambiguous fails the link instead of silently rebinding):
#
#     {"schema": "azure-clean.copy-links.v1",
#      "units": {"town/func_8046BBF8": {"func_806D2C3C": "func_8001643C"}}}
#
# The rule (copy_link_target): the callee TU is the home whose symbol is func_<H> (its synthetic row key, or its
# entry vma for a true-space home). A record of {"copy": "func_<X>", "source": "src/...c"} also requires
# the home TU to be that source file. Its instances (home + placements) are the link-list code entries of that home;
# exactly ONE instance must lie in the caller's load image and it must be a placement (if the home itself is the
# only instance there, the name already links and no record is needed).  Unrecorded units and unrecorded symbols are
# untouched, so a home unit may still call the home address of a TU that also has a copy in its image.
# Placement units keep rules 1-6 above (rule 3 is the placement form of the same idea).
#
# A record of {"copy": "func_<X>", "source": "src/...c", "foff": "0x<F>"} states the copy itself, for a caller that no
# load image contains or whose image holds several instances (stated_copy). It is taken only when all of these hold:
# the callee has one home; the placement at file offset F is an instance of it and runs at X; X and F lie in the
# caller's own load (both are as far from the caller's address and offset); and the retail words of the copy are those
# of its home apart from address fields that correspond one to one. When other homes have the same words too, what
# the copy reaches decides (decide_home): it has to be what the named home reaches, and not what any other one reaches.
# A missing container refuses.
# ---------------------------------------------------------------------------------------------------------------

COPY_LINKS = "copy_links.json"
COPY_SCHEMA = "azure-clean.copy-links.v1"


def copy_links_path(root):
    return link_dir(root) / COPY_LINKS


@lru_cache(maxsize=8)
def _copy_links(stamp):
    if not stamp:
        return {}
    path = stamp[0][0]
    doc = json.loads(Path(path).read_text())
    if doc.get("schema") != COPY_SCHEMA or set(doc) != {"schema", "units"} or not isinstance(doc["units"], dict):
        raise ValueError("copy links: schema/keys")
    out = {}
    for row, links in doc["units"].items():
        if not isinstance(row, str) or not re.fullmatch(r"[a-z_]+/\w+", row) or not isinstance(links, dict) or not links:
            raise ValueError("copy links: bad unit record " + repr(row))
        rec = {}
        for home, copy in links.items():
            source = None
            if isinstance(copy, dict):
                source = copy.get("source")
                if (set(copy) not in ({"copy", "source"}, {"copy", "source", "foff"})
                        or not re.fullmatch(r"0x[0-9A-F]+", str(copy.get("foff", "0x0"))) or not isinstance(source, str)
                        or not re.fullmatch(r"src/(?:[\w.-]+/)*[\w.-]+\.c", source)
                        or str(Path(source)) != source or ".." in Path(source).parts):
                    raise ValueError("copy links: %s maps %s with an invalid source record" % (row, home))
                copy = copy["copy"]
            mh, mc = ADDR.fullmatch(home), ADDR.fullmatch(str(copy))
            if not mh or not mc or mh.group(1) != "func" or mc.group(1) != "func" or home == copy:
                raise ValueError("copy links: %s maps %s -> %s (two distinct func_ symbols required)" % (row, home, copy))
            rec[int(mh.group(2), 16)] = (int(mc.group(2), 16), source)
        out[row] = rec
    return out


def copy_links(root):
    """{caller row id: {home address: (copy address, optional source path)}}."""
    path = copy_links_path(root)
    return _copy_links(_stamp([path]) if path.is_file() else ())


@lru_cache(maxsize=8)
def _stated_copies(stamp):
    if not stamp:
        return {}
    _copy_links(stamp)                                      # schema/symbol validation
    out = {}
    for row, links in json.loads(Path(stamp[0][0]).read_text())["units"].items():
        for home, copy in links.items():
            if isinstance(copy, dict) and "foff" in copy:
                out.setdefault(row, {})[int(home[-8:], 16)] = int(copy["foff"], 16)
    return out


def stated_copies(root):
    """{caller row id: {home address: file offset of the stated copy}} for the records that state one."""
    path = copy_links_path(root)
    return _stated_copies(_stamp([path]) if path.is_file() else ())


def write_copy_links(root, units):
    """Write the canonical record, using a copy symbol or a copy/source object for each home symbol."""
    path = copy_links_path(root)
    units = {r: dict(sorted(v.items())) for r, v in sorted(units.items()) if v}
    if not units:
        if path.exists():
            path.unlink()
        return
    path.write_text(json.dumps({"schema": COPY_SCHEMA, "units": units}, indent=1, sort_keys=True) + "\n")


def is_load_view(image, vma):
    """The complete load images the production link builds (tools/link/combined.selected_images)."""
    return (image in ("town/engine", "dungeon/engine") or image.startswith("dungeon/bank_")
            or (image.startswith("town/") and vma == 0x80016000))


def callee_home(tables, address, source=None):
    """The unique home matching the symbol or body vma and, when supplied, the source file."""
    _, _, by_row, _ = tables
    hits = [e for e in by_row.values() if e["row"] == e["home"]
            and (source is None or e["tu"] == source)
            and (e["row"].split("/", 1)[1] == "func_%08X" % address
                 or e["vma"] + e.get("body_offset", 0) == address)]
    if len(hits) != 1:
        qualified = " in " + source if source is not None else ""
        raise ValueError("copy link: func_%08X names %d placed homes%s" % (address, len(hits), qualified))
    return hits[0]


def copy_link_target(tables, image, address, source=None):
    """Same-image copy rule: the vma of the unique placement of func_<address>'s TU inside link image `image`."""
    images, _, by_row, _ = tables
    img = images.get(image)
    if img is None or img["vma"] is None:
        raise ValueError("copy link: %s is not a link-list load image" % image)
    home = callee_home(tables, address, source)
    inside = [e for e in by_row.values() if e["home"] == home["row"] and e["container"] == img["container"]
              and img["foff"] <= e["foff"] < img["foff"] + img["size"]]
    if len(inside) != 1:
        raise ValueError("copy link: %s holds %d instances of %s (the rule needs exactly one)"
                         % (image, len(inside), home["row"]))
    if inside[0] is home:
        raise ValueError("copy link: %s holds the home of %s itself, not a copy" % (image, home["row"]))
    return inside[0]["vma"]


def split_path(root, row):
    return Path(root) / "ledger/splits" / (row.split("/", 1)[0] + ".jsonl")


@lru_cache(maxsize=16)
def _split_places(stamp):
    out = {}
    for line in Path(stamp[0][0]).read_text().splitlines():
        rec = json.loads(line) if line.strip() else {}
        if "func_vram" in rec and "foff" in rec:
            out.setdefault(rec["func_vram"], []).append((rec["foff"], split_vma(rec)))
    return out


def caller_place(root, row):
    """(file offset, runtime address) of a caller row, from the split ledger."""
    path = split_path(root, row)
    hits = _split_places(_stamp([path])).get(row.split("/", 1)[1], []) if path.is_file() else []
    if len(hits) != 1 or hits[0][1] is None:
        raise ValueError("copy link: %s has %d split records with an address" % (row, len(hits)))
    return hits[0]


RETAIL = {"main": "MAIN_MAIN.BIN", "town": "TOWN_TOWN.BIN", "dungeon": "DUNGEON_DUNGEON.BIN", "ovmovie": "OVMOVIE.BIN"}


def _entry_words(root, entry):
    path = Path(root) / "work/disc/containers" / RETAIL[entry["container"]]
    if not path.is_file():
        raise ValueError("copy link: the retail container %s is needed to compare a stated copy" % path.name)
    offset = entry.get("body_offset", 0)
    with path.open("rb") as f:
        f.seek(entry["foff"] + offset)
        data = f.read(entry["size"] - offset)
    if len(data) != entry["size"] - offset or len(data) % 4:
        raise ValueError("copy link: %s lies outside its container" % entry["row"])
    return struct.unpack("<%dI" % (len(data) // 4), data)


def _relocations(*args):
    """tools/lint/placed_copies.relocations: the one reader of address fields in retail words.  The build runs a copy of
    this file in build_ovl/tools, as far below the root as tools/gate."""
    global _placed_copies
    if _placed_copies is None:
        spec = importlib.util.spec_from_file_location(
            "_linklist_placed_copies", Path(__file__).resolve().parents[2] / "tools/lint/placed_copies.py")
        _placed_copies = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(_placed_copies)
    return _placed_copies.relocations(*args)


_placed_copies = None


def same_routine(root, home, copy):
    """Problems of `copy` as an instance of `home` on the disc: every word equal, or an address field, and the
    addresses of the two bodies in one-to-one correspondence."""
    a, b = home["vma"] + home.get("body_offset", 0), copy["vma"] + copy.get("body_offset", 0)
    problems, pairs = _relocations(_entry_words(root, home), _entry_words(root, copy), a, b)
    there, back = {}, {}
    for _, k, ta, tb in pairs:
        if there.setdefault(ta, tb) != tb or back.setdefault(tb, ta) != ta:
            problems = problems + ["word %d: %08x -> %08x is not one-to-one" % (k, ta, tb)]
    return problems


def _extents(tables, entry):
    """([(first, end)] of the load images around `entry`, True when one of them is a load the production link builds)."""
    images = tables[0]
    delta = entry["vma"] - entry["foff"]
    names = [n for n in caller_images(tables, entry["container"], entry["foff"]) if images[n]["vma"] - images[n]["foff"] == delta]
    whole = bool(names)
    names = {*names, entry["image"]} if entry.get("image") else set(names)
    return [(images[n]["vma"], images[n]["vma"] + images[n]["size"]) for n in names if images[n]["vma"] is not None], whole


def _stands_at(tables, entry, address):
    """What a body placed by `entry` reaches at `address`: (container, file offset) of its own load or of its container's
    engine, ("resident", address) for the main program, the scratchpad and other fixed memory, None when it cannot be told."""
    images = tables[0]
    extents, whole = _extents(tables, entry)
    if any(lo <= address < hi for lo, hi in extents):
        return entry["container"], address - entry["vma"] + entry["foff"]
    engine = images.get(entry["container"] + "/engine")
    if engine is not None and engine["vma"] is not None and _inside(engine, address):
        return entry["container"], address - engine["vma"] + engine["foff"]
    return ("resident", address) if whole or address < 0x80000000 else None


def _same_target(root, tables, a, b):
    """Do two places (from _stands_at) hold one routine or datum?  True, False, or None when nothing says it."""
    if a is None or b is None:
        return None
    if a == b:
        return True
    ea, eb = tables[1].get(a), tables[1].get(b)
    if ea is not None and eb is not None:
        return ea["home"] == eb["home"]
    known = ea or eb
    if known is not None and "resident" not in (a[0], b[0]):
        # One of them is in no link list.  The disc can say that it is another routine, not that it is the same.
        offset = known["vma"] - known["foff"]
        there = [dict(container=c, foff=f, vma=f + offset, size=known["size"], row="%s 0x%X" % (c, f)) for c, f in (a, b)]
        return False if same_routine(root, *there) else None
    if a[0] == b[0] == "resident" or known is not None:
        return False
    return None


def compare_targets(root, tables, home, copy):
    """How the addresses of `copy` on the disc speak for `home`: ("agrees", ""), ("differs", why) or ("open", why)."""
    a, b = home["vma"] + home.get("body_offset", 0), copy["vma"] + copy.get("body_offset", 0)
    still = ""
    for _, k, ta, tb in _relocations(_entry_words(root, home), _entry_words(root, copy), a, b)[1]:
        same = _same_target(root, tables, _stands_at(tables, home, ta), _stands_at(tables, copy, tb))
        if same is False:
            return "differs", "word %d reaches 0x%08X there, 0x%08X at home" % (k, tb, ta)
        if same is None:
            still = still or "word %d: nothing says whether 0x%08X there is 0x%08X at home" % (k, tb, ta)
    return ("open", still) if still else ("agrees", "")


def other_homes(root, tables, home, copy):
    """The other homes that have the words of `copy`: short bodies, and routines that differ only in what they call."""
    size = home["size"] - home.get("body_offset", 0)
    return [e for e in tables[2].values() if e["row"] == e["home"] and e is not home
            and e["size"] - e.get("body_offset", 0) == size and not same_routine(root, e, copy)]


def decide_home(root, tables, home, copy):
    """Problem of `home` as the home of `copy` when other homes have the same words, or None.

    What each home reaches is then compared with what the copy reaches on the disc.  Exactly one home may agree, every
    other one has to differ somewhere, and the one that agrees has to be `home`."""
    others = other_homes(root, tables, home, copy)
    if not others:
        return None
    found = {e["tu"] + " " + e["row"]: compare_targets(root, tables, e, copy) for e in [home, *others]}
    mine = home["tu"] + " " + home["row"]
    if found[mine][0] == "agrees" and all(v[0] == "differs" for n, v in found.items() if n != mine):
        return None
    return "%d homes have its words and the addresses do not single out the one named: %s" % (
        len(found), "; ".join("%s %s" % (n, " ".join(v).strip()) for n, v in sorted(found.items())))


def stated_copy(root, tables, row, address, source, recorded, foff):
    """The address of a stated copy (the record with `foff` above), or ValueError."""
    _, by_place, _, _ = tables
    home = callee_home(tables, address, source)
    container = family(row.split("/", 1)[0])
    entry = by_place.get((container, foff))
    what = "copy link: %s func_%08X: " % (row, address)
    if entry is None:
        raise ValueError(what + "no link list places a routine at %s 0x%X" % (container, foff))
    if entry["home"] != home["row"]:
        raise ValueError(what + "0x%X holds %s, not %s" % (foff, entry["home"], home["row"]))
    if entry is home:
        raise ValueError(what + "0x%X is the home itself, not a copy" % foff)
    if entry["vma"] is None or entry["vma"] + entry.get("body_offset", 0) != recorded:
        raise ValueError(what + "the copy at 0x%X does not run at 0x%08X" % (foff, recorded))
    caller_foff, caller_vma = caller_place(root, row)
    if entry["vma"] - foff != caller_vma - caller_foff:
        raise ValueError(what + "the copy at 0x%X is not in the caller's load" % foff)
    problems = same_routine(root, home, entry)
    if problems:
        raise ValueError(what + "the copy differs from its home on the disc: " + problems[0])
    problem = decide_home(root, tables, home, entry)
    if problem:
        raise ValueError(what + problem)
    return recorded


def caller_images(tables, container, foff):
    """The load images (link-list views the production link builds) that contain a caller at (container, foff)."""
    images = tables[0]
    return sorted(name for name, img in images.items() if img["container"] == family(container)
                  and img["vma"] is not None and is_load_view(name, img["vma"])
                  and img["foff"] <= foff < img["foff"] + img["size"])


def registering_view(tables, row, container, foff):
    """[image] when `row` is a home entry at (container, foff) of a link-list view with a vma, else []."""
    images, _, by_row, _ = tables
    entry = by_row.get(row)
    if (entry is None or entry["row"] != entry["home"] or entry["container"] != family(container)
            or entry["foff"] != foff or images[entry["image"]]["vma"] is None):
        return []
    return [entry["image"]]


def copy_link_renames(root, row, image=None, *, container=None, foff=None):
    """{func_<home>: func_<copy>} for a recorded caller row, each checked against the rule.

    With `image` the rule is evaluated in that load image (the production image link); otherwise in every load
    image containing (container, foff) (the window gate), which must all agree.  A row that no load image
    contains is checked in the one link-list view that registers it at that offset (a diagnostic view the build
    links on its own).  {} for an unrecorded row."""
    record = copy_links(root).get(row)
    if not record:
        return {}
    tables = load(root)
    stated = stated_copies(root).get(row, {})
    out = {}
    for home, copy_foff in sorted(stated.items()):
        recorded, source = record[home]
        out["func_%08X" % home] = "func_%08X" % stated_copy(root, tables, row, home, source, recorded, copy_foff)
    record = {h: v for h, v in record.items() if h not in stated}
    if not record:
        return out
    scope = [image] if image is not None else (caller_images(tables, container, foff)
                                               or registering_view(tables, row, container, foff))
    if not scope:
        raise ValueError("copy link: %s lies in no load image and no link-list view registers it there" % row)
    for home, (recorded, source) in sorted(record.items()):
        for name in scope:
            got = copy_link_target(tables, name, home, source)
            if got != recorded:
                raise ValueError("copy link: %s func_%08X binds to 0x%08X in %s, the record says 0x%08X"
                                 % (row, home, got, name, recorded))
        out["func_%08X" % home] = "func_%08X" % recorded
    return out


def copy_link_object(root, row, obj, image=None, *, container=None, foff=None, log=None):
    """Bind a recorded home unit's references to the copies in its image (object rewritten in place)."""
    renames = copy_link_renames(root, row, image, container=container, foff=foff)
    if not renames:
        return {}
    out = subprocess.run([NM, str(obj)], capture_output=True, text=True, check=True).stdout
    names = {l.split()[-1] for l in out.splitlines() if l.split()}
    undefined = {l.split()[-1] for l in out.splitlines() if len(l.split()) == 2 and l.split()[0] == "U"}
    missing = sorted(set(renames) - undefined)
    if missing:
        raise ValueError("copy link: %s records %s, which its object does not import" % (row, ", ".join(missing)))
    if any(n in names and n not in undefined for n in renames.values()):
        raise ValueError("copy link: %s defines a copy symbol itself" % row)
    if log is not None:
        Path(log).write_text("".join("%s -> %s\n" % kv for kv in sorted(renames.items())))
    _redefine(obj, renames)
    return renames


def copy_link_files(root, row_ids):
    """Inputs that decide a recorded unit's copy links: the record and the link lists of the callees' instances."""
    links = copy_links(root)
    rows = [r for r in row_ids if r in links]
    if not rows:
        return []
    tables = load(root)
    images, _, by_row, _ = tables
    out = {str(copy_links_path(root))}
    for r in rows:
        for home, (_, source) in links[r].items():
            try:
                h = callee_home(tables, home, source)
            except ValueError:
                continue
            out.update(images[e["image"]]["path"] for e in by_row.values() if e["home"] == h["row"])
        if r in stated_copies(root):
            out.add(str(split_path(root, r)))
    base = Path(root).absolute()
    return sorted(str(Path(p).absolute().relative_to(base)) for p in out)


def window_files(root, row_ids):
    """Link-list files that decide the bytes of these rows (bound into window inputs): for every placement among
    them its own image (rules 1-3, 5), its home's image (rule 4) and the home image of every other placement in
    its image (rule 3). Home rows and own-file rows bind nothing, so with no placements this is [] and a
    link-list edit re-keys only the windows holding affected placements."""
    images, _, by_row, _ = load(root)
    members = {}
    for e in by_row.values():
        members.setdefault(e["image"], []).append(e)
    out = set()
    for rid in row_ids:
        e = by_row.get(rid)
        if e is None or e["home"] == rid:
            continue
        out.add(images[e["image"]]["path"])
        for x in [e, *members[e["image"]]]:
            if x["home"] != x["row"]:
                out.add(images[by_row[x["home"]]["image"]]["path"])
    out.update(str(Path(root).absolute() / p) for p in copy_link_files(root, row_ids))
    # These records authorize no-region bases. Their bytes are proof inputs too.
    for img in images.values():
        if img["path"] in out and img.get("load_evidence"):
            out.add(str(Path(root) / img["load_evidence"]["path"]))
    base = Path(root).absolute()
    return sorted(str(Path(p).absolute().relative_to(base)) for p in out)


# Load-region record kinds that establish a link base (ledger/instance_load_regions.jsonl). A record
# with any other method (a heuristic or a future free-form kind) cannot authorize a no-region base.
LOAD_METHODS = ("validated ", "internal link-evidence")


def placement_vma(root, container, foff, size, row, proven_delta=None, *, allow_legacy=False):
    """A fileless placement's load address, checked against a proven region or load record.

    Solved regions still require rowbase promotion. A no-region image must bind an exact
    current instance-load-region record; free-form evidence text cannot authorize a base.
    """
    e = placement(root, container, foff, row)
    if e is None or e["home"] == row:
        return None
    if e["size"] != size:
        raise ValueError("placement extent differs from split: " + row)
    img = load(root)[0][e["image"]]
    # Existing placements keep their original proven-rowbase/window behavior.
    # Only an explicitly evidenced image opts into the new no-region link path.
    if allow_legacy and not img.get("load_evidence"):
        return None
    if proven_delta is not None:
        if e["vma"] != foff + proven_delta:
            raise ValueError("placement vma disagrees with proven rowbase: " + row)
        return e["vma"]
    root = Path(root)
    from gate_read_cache import read_records
    region_path = root / "config/overlays" / (family(container) + ".rowbase.jsonl")
    for region in read_records(region_path) if region_path.exists() else ():
        if num(region["foff_start"]) <= foff < num(region["foff_end"]):
            raise ValueError("placement requires proven rowbase promotion: " + row)
    img = load(root)[0][e["image"]]
    proof = img.get("load_evidence")
    if proof is None:
        raise ValueError("placement image has no checked load evidence: " + row)
    hits = [r for r in read_records(root / proof["path"])
            if hashlib.sha256(json.dumps(r, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
            == proof["record_sha256"]]
    if len(hits) != 1:
        raise ValueError("placement load evidence is missing or stale: " + row)
    r = hits[0]
    if (r.get("schema") != "azure-clean.instance-load-region.v1"
            or r["container"] != family(container)
            or not isinstance(r.get("method"), str) or not r["method"].startswith(LOAD_METHODS) or not r.get("evidence")
            or not num(r["foff"]) <= img["foff"] < img["foff"] + img["size"] <= num(r["foff"]) + num(r["size"])
            or num(r["base"]) - num(r["foff"]) != num(r["delta"])
            or img["vma"] - img["foff"] != num(r["delta"])):
        raise ValueError("placement image disagrees with load evidence: " + row)
    return e["vma"]


def split_vma(rec):
    """The address a split record's object is linked at (its true base when it has one)."""
    if isinstance(rec.get("true_vram"), int):
        return rec["true_vram"]
    if rec.get("true_name") and ADDR.match(rec["true_name"]):
        return int(rec["true_name"][-8:], 16)
    return rec.get("vram")


def check(root, splits, registry, tu_of):
    """Consistency of the link lists with the row database (tools/row_db.py check). Returns a list of problems.
    splits: {container: [split records]} (dungeon_engine mirror excluded); registry: {row id: rows.jsonl record};
    tu_of(row id) -> the resolved source path of an own-file row, relative to the root."""
    try:
        images, _, by_row, _ = load(root)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        return ["link lists: " + str(exc)]
    if not by_row:
        return []
    bad = []
    if (Path(root)/'config/overlays/module_placements.json').exists():
        try:
            import overlay_module_placements as MP
            MP.load(root)
            G=MP.authority()
            if G.read_json(Path(root)/'ledger/splits/overlay_modules.build.json')!=G.graph(root):
                bad.append('module placement physical graph stale')
        except (OSError,ValueError,KeyError,TypeError) as exc:
            bad.append('module placements: '+str(exc))
    index = {}
    for cont, recs in splits.items():
        for r in recs:
            if r.get("func_vram") and not r.get("rerun"):
                index.setdefault(cont + "/" + r["func_vram"], []).append(r)
    module_rows = set()
    module_body = {}
    mpath = Path(root) / "config/overlays/modules.json"
    if mpath.exists():
        for m in json.loads(mpath.read_text()).get("modules", []):
            module_rows.update(a["id"] for k in ("members", "data_members") for a in m.get(k, []))
            module_body.update((a["id"], a.get("body_offset", 0)) for a in m.get("members", []))
    for rid, e in sorted(by_row.items()):
        where = "link list %s: %s" % (e["image"], rid)
        recs = index.get(rid, [])
        if len(recs) != 1:
            bad.append("%s has %d split records" % (where, len(recs))); continue
        s = recs[0]
        if s.get("result") != "MATCH" or s.get("source_kind", "c") != "c":
            bad.append(where + " is not a MATCH C row")
        if s.get("foff") != e["foff"] or int(s.get("size") or 0) != e["size"]:
            bad.append(where + " extent differs from its split record")
        if split_vma(s) != e["vma"]:
            bad.append("%s vma 0x%X, split record links at 0x%X" % (where, e["vma"], split_vma(s) or 0))
        # A placement is linked under the name of its address in the image; configure stops at any other name.
        name = s.get("true_name")
        if e["home"] != rid and (name or images[e["image"]].get("load_evidence")):
            expected = "%s_%08X" % ("D" if s.get("row_kind") == "data" else "func", e["vma"])
            if name != expected:
                bad.append("%s split true_name %s, the image address names it %s" % (where, name, expected))
        if rid in module_rows and e["home"] != rid:
            # A home may be a module member: its member file is compiled standalone at the placement and the
            # window gate proves it (or fails closed). A placement row inside a module is a module placement.
            bad.append(where + " is both a home module member and a copy (duplicate physical ownership)")
        if "body_offset" in e and (module_body.get(rid) != e["body_offset"]
                                   or s.get("native_prefix_bytes") != e["body_offset"]):
            # The prefix stays with its module owner: the module member, the split record and this entry
            # must agree on it before any body-only copy is accepted.
            bad.append(where + " body_offset disagrees with its module member or split prefix")
        reg = registry.get(rid)
        if reg is None:
            bad.append(where + " is not registered"); continue
        if e["home"] == rid:
            if reg.get("source_row"):
                bad.append(where + " is a home but carries source_row")
            elif tu_of(rid) != e["tu"]:
                bad.append("%s tu %s, the home row's source is %s" % (where, e["tu"], tu_of(rid)))
        elif reg.get("source_row") != e["home"]:
            bad.append("%s source_row %s, link list home %s (rerun tools/registry.py)" % (where, reg.get("source_row"), e["home"]))
    for rid, reg in registry.items():
        if reg.get("source_row") and rid not in by_row:
            bad.append("registry: %s carries source_row but no link list places it" % rid)
    return bad
