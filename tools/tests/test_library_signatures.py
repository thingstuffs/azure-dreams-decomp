"""tools/library_signatures.py: a library range of an overlay has to be the object that its signature describes."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools import library_signatures as T

BASE = 0x80100000
AT = 0x40
CALL = 0x8002D010
YAML = '''segments:
  - type: code
    start: 0x800
    vram: 0x8002D000
    subsegments:
      - [0x800, asm, psyq/libetc/A] # called
      - [0x840, c, game]
      - [0x880]
'''
jump = lambda to: 0x0C000000 | (to & 0x0FFFFFFF) >> 2
# first: lui/addiu of the data block, a call out, return.  second: a jump to a label inside, lui/lw of the block, return
WORDS = [0x3C048010, 0x24840100, jump(CALL), 0, 0x03E00008, 0, jump(BASE + AT + 0x24), 0x3C028010, 0x8C420108, 0x24030007, 0x03E00008, 0]
CODE = struct.pack('<12I', *WORDS)
FIELDS = {0x00: 2, 0x04: 2, 0x08: 3, 0x18: 3, 0x1C: 2, 0x20: 2}


def signature(code=CODE, name='LIB.OBJ'):
    text = ['??' if (i & ~3) in FIELDS and i % 4 < FIELDS[i & ~3] else '%02X' % b for i, b in enumerate(code)]
    return dict(name=name, sig=' '.join(text), labels=[dict(name='first', offset=0), dict(name='second', offset=0x18), dict(name='loc_24', offset=0x24)])


def of_disc(lines, blob):
    """The lines, those of code with the digest of the bytes that stand in the file now."""
    return [dict(x, disc_sha256=T.hashlib.sha256(blob[x['foff']:x['foff'] + x['size']]).hexdigest()) if 'routines' in x else x for x in lines]


class Signatures(unittest.TestCase):
    def setUp(self):
        hold = tempfile.TemporaryDirectory(); self.addCleanup(hold.cleanup); self.root = Path(hold.name)
        for d in ('ledger', 'config', 'sig/370', 'sig/400', 'work/disc/containers'): (self.root / d).mkdir(parents=True)
        (self.root / 'config/slus_006.14.yaml').write_text(YAML)
        (self.root / 'config/slus_006.14.symbols.txt').write_text('Called = 0x8002d010; // type:func\nGame = 0x8002d050; // type:func\n')
        for release in ('370', '400'): (self.root / 'sig' / release / 'LIB.LIB.json').write_text(json.dumps([signature()]))
        (self.root / 'ledger/containers.jsonl').write_text(json.dumps(dict(container='ovl', file='OVL.BIN')) + '\n')
        self.spec = dict(schema=T.SCHEMA, container='ovl', foff=AT, vma=BASE + AT, library='LIB', object='LIB.OBJ', releases=['3.7', '4.0'],
                         calls=['Called'], data=[[BASE + 0x100, BASE + 0x110, 'its table']])
        self.blob = bytearray(0x200); self.blob[AT:AT + len(CODE)] = CODE; self.blob[0x100:0x110] = bytes(range(1, 17))
        self.write([T.line_of(self.spec, self.root / 'sig')])
        self.regions([(AT, len(CODE), 'sdk_asm'), (0x100, 16, 'sdk_data')])

    def write(self, lines, digest=True): (self.root / T.LEDGER).write_text(''.join(json.dumps(x) + '\n' for x in (of_disc(lines, self.blob) if digest else lines)))
    def regions(self, spans): (self.root / T.REGIONS).write_text(''.join(json.dumps(dict(container='ovl', foff=a, size=n, category=c, active=True)) + '\n' for a, n, c in spans))
    def line(self): return json.loads((self.root / T.LEDGER).read_text().splitlines()[0])
    def found(self): return T.findings(self.root, 'ovl', bytes(self.blob))
    def word(self, at, value): struct.pack_into('<I', self.blob, AT + at, value)
    def refused(self, words):
        found = self.found(); self.assertTrue(any(words in x for x in found), found)

    def test_equal(self): self.assertEqual(self.found(), [])
    def test_no_library_bytes_in_the_ledger(self):
        text = (self.root / T.LEDGER).read_text(); self.assertNotIn('sig', self.line()); self.assertNotIn(CODE[0x10:0x18].hex(), text.lower())
    def test_each_fixed_byte(self):
        for at in range(len(CODE)):
            if at % 4 < FIELDS.get(at & ~3, 0): continue
            old = self.blob[AT + at]; self.blob[AT + at] ^= 1
            self.refused('differs from the library in ' + ('first' if at < 0x18 else 'second')); self.blob[AT + at] = old
        self.assertEqual(self.found(), [])
    def test_each_byte_is_held_by_the_digest(self):
        """Also the bytes of the address fields, whose signature only asks where they lead."""
        for at in range(len(CODE)):
            for flip in (1, 0x80, 0xFF):
                self.blob[AT + at] ^= flip; self.refused('ovl 0x40..0x70 LIB/LIB.OBJ: the bytes are not those of the digest'); self.blob[AT + at] ^= flip
        self.assertEqual(self.found(), [])
    def test_address_that_moves_inside_its_block(self):
        self.word(0x04, 0x24840104); self.assertEqual(self.found(), ['ovl 0x40..0x70 LIB/LIB.OBJ: the bytes are not those of the digest that the line has of the disc'])
    def test_signature_changed_and_digest_right(self):
        line = self.line(); line['routines'][1][2] = '0' * 64; self.write([line]); self.assertEqual(self.found(), ['ovl 0x40 LIB/LIB.OBJ: a byte outside the address fields differs from the library in second'])
    def test_line_without_a_digest(self):
        for line in ({k: v for k, v in self.line().items() if k != 'disc_sha256'}, dict(self.line(), disc_sha256='')):
            self.write([line], digest=False); self.assertEqual(self.found(), ["ovl 0x40..0x70 LIB/LIB.OBJ: the line has no digest of the disc's bytes (--digests makes it)"])
    def test_range_shorter(self):
        self.regions([(AT, len(CODE) - 8, 'sdk_asm'), (0x100, 16, 'sdk_data')]); self.refused('is longer than its library range: 0x68')
    def test_range_longer(self):
        self.regions([(AT, len(CODE) + 4, 'sdk_asm'), (0x100, 16, 'sdk_data')]); self.refused('covers the library range 0x40..0x74 at 0x70')
    def test_no_line(self): self.write([]); self.refused('no object of ledger/library_signatures.jsonl covers the library range'); self.refused('no library object names the library data')
    def test_line_cut_to_fit(self):
        self.write([dict(self.line(), size=len(CODE) - 8)]); self.regions([(AT, len(CODE) - 8, 'sdk_asm'), (0x100, 16, 'sdk_data')]); self.refused('differs from the library in second')
    def test_overlap(self): self.write([self.line(), dict(self.line(), foff=AT + 8)]); self.refused('overlap at 0x48')
    def test_jump_inside_to_no_label(self): self.word(0x18, jump(BASE + AT + 0x20)); self.refused('the jump at +0x18 leads to 0x80100060, which is no label')
    def test_jump_into_the_game(self): self.word(0x08, jump(0x8002D050)); self.refused('the jump at +0x8 leads to 0x8002D050'); self.refused('nothing in the object leads to Called')
    def test_game_routine_named_as_library(self): self.write([dict(self.line(), calls=['Game'])]); self.refused('Game is no library routine')
    def test_data_elsewhere(self): self.word(0x04, 0x24840200); self.refused('the data at +0x4 leads to 0x80100200')
    def test_half_without_the_other(self): 
        self.assertEqual(T.addresses(self.line(), CODE)[1], [])
        other = struct.pack('<12I', WORDS[0], 0x24A40100, *WORDS[2:]); self.assertEqual(T.addresses(self.line(), other)[1], [0, 4])
    def test_data_record_of_another_size(self): self.regions([(AT, len(CODE), 'sdk_asm'), (0x100, 20, 'sdk_data')]); self.refused('no library object names the library data 0x100..0x114')
    def test_outside_is_named_and_counted(self):
        self.word(0x08, jump(0x80070000)); self.refused('leads to 0x80070000')
        self.write([dict(self.line(), calls=[], outside=[[0x80070000, 'Called', 'not on the disc']])]); self.assertEqual(self.found(), [])
    def test_fields_that_hide_bytes(self):
        self.word(0x24, 0x2403FFFF); line = self.line(); line['halves'].append(0x24); self.write([line])
        self.assertTrue(self.found()); self.signed('the line is not what the signature')

    def signed(self, words):
        import contextlib, io
        (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob)
        with contextlib.redirect_stdout(io.StringIO()) as out: code = T.main(['--root', str(self.root), '--signatures', str(self.root / 'sig')])
        self.assertEqual(code, 1 if words else 0, out.getvalue()); self.assertIn(words, out.getvalue())

    def test_signature_files(self): self.signed('')
    def digests(self, *more):
        import contextlib, io
        (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob)
        with contextlib.redirect_stdout(io.StringIO()) as out: code = T.main(['--root', str(self.root), '--digests', *more])
        return code, out.getvalue().splitlines()[-1]
    def test_digests_are_made_once(self):
        whole = (self.root / T.LEDGER).read_text(); self.assertEqual(self.digests(), (0, '0 digests written')); self.assertEqual((self.root / T.LEDGER).read_text(), whole)
        line = self.line(); want = line.pop('disc_sha256'); self.write([line], digest=False); self.assertEqual(self.digests(), (0, '1 digests written'))
        self.assertEqual(self.line()['disc_sha256'], want); self.assertEqual(self.found(), [])
    def test_digests_do_not_hide_a_fault(self):
        """Neither a wrong digest that is there nor a line that the signature refuses gets a new one."""
        self.write([dict(self.line(), disc_sha256='0' * 64)], digest=False); self.nothing_written()
        line = {k: v for k, v in self.line().items() if k != 'disc_sha256'}; self.write([line], digest=False); self.word(0x24, 0x24030008); self.nothing_written()
        self.word(0x24, WORDS[9]); self.write([dict(line, halves=[*line['halves'], 0x24])], digest=False); self.nothing_written('--signatures', str(self.root / 'sig'))
    def nothing_written(self, *more):
        before = (self.root / T.LEDGER).read_text(); self.assertEqual(self.digests(*more), (1, 'nothing written')); self.assertEqual((self.root / T.LEDGER).read_text(), before)
    def test_line_made_from_the_disc(self):
        """A line that somebody makes from the bytes of a range of the game agrees with the disc.  The signature files refuse it."""
        self.word(0x24, 0x24030008); code = bytes(self.blob[AT:AT + len(CODE)]); line = self.line()
        for r, d in zip(line['routines'], T.digests(T.masked(code, line), [0, 0x18])): r[2] = d
        self.write([line]); self.assertEqual(self.found(), []); self.signed('the line is not what the signature')
    def test_releases_that_differ(self):
        (self.root / 'sig/400/LIB.LIB.json').write_text(json.dumps([signature(CODE[:-4] + b'\1\0\0\0')]))
        with self.assertRaisesRegex(ValueError, 'release 4.0 is not the same as 3.7'): T.line_of(self.spec, self.root / 'sig')



def library(*objects):
    """A library file with these (name, records)."""
    out = b'LIB\x01'
    for name, unit in objects:
        unit = b'LNK\x02' + unit + b'\0'; out += name.ljust(8).encode() + struct.pack('<III', 0, 20, 20 + len(unit)) + unit
    return out


HEAD = b'\x2e\x07' + b'\x10' + struct.pack('<HHB', 3, 0, 8) + b'\x05.data' + b'\x06\x03\0'
DATA = bytes(range(1, 9)) + bytes(4) + bytes(range(20, 24))
UNIT = HEAD + b'\x02\x08\0' + DATA[:8] + b'\x08\x04\0\0\0' + b'\x02\x04\0' + DATA[12:]


class DataOnly(Signatures):
    """The block that the code names is an object of its own, without code."""
    def setUp(self):
        super().setUp(); self.blob[0x100:0x110] = DATA
        for release in ('460', '470'):
            (self.root / 'lib' / release).mkdir(parents=True); (self.root / 'lib' / release / 'LIB.LIB').write_bytes(library(('OTHER', HEAD), ('TABLE', UNIT)))
        self.table = T.data_line_of(dict(schema=T.SCHEMA, container='ovl', foff=0x100, vma=BASE + 0x100, library='LIB', object='TABLE.OBJ', releases=['4.6', '4.7']), self.root / 'lib')
        self.both()

    def both(self, **change): self.write([self.line(), dict(self.table, **change)])

    def test_line(self): self.assertEqual((self.table['size'], self.table['data_sha256']), (16, T.hashlib.sha256(DATA).hexdigest()))
    def test_each_data_byte(self):
        for at in range(16):
            self.blob[0x100 + at] ^= 1; self.refused('0x100 LIB/TABLE.OBJ: the data differ from the library'); self.blob[0x100 + at] ^= 1
    def test_another_size(self): self.both(size=12); self.refused('no record of library data has its 12 bytes'); self.refused('the data differ')
    def test_no_record(self): self.regions([(AT, len(CODE), 'sdk_asm')]); self.refused('no record of library data has its 16 bytes')
    def test_nobody_reads_it(self): self.write([dict(self.line(), data=[]), self.table]); self.refused('0x100 LIB/TABLE.OBJ: no code of a library object leads into it')
    def test_another_address(self): self.both(vma=BASE + 0x104); self.refused('does not stand at the address where the code looks for it')
    def test_releases_differ(self):
        (self.root / 'lib/470/LIB.LIB').write_bytes(library(('TABLE', UNIT.replace(DATA[:8], bytes(8)))))
        with self.assertRaisesRegex(ValueError, 'the releases are not the same'): T.data_line_of(self.table, self.root / 'lib')
    def test_object_with_addresses(self):                    # kind 10: a field that the linker fills in
        (self.root / 'lib/460/LIB.LIB').write_bytes(library(('TABLE', UNIT + b'\x0a\x10\0\0\2\7\0')))
        with self.assertRaisesRegex(ValueError, 'address fields'): T.data_line_of(self.table, self.root / 'lib')
    def test_command(self):
        run = lambda: T.main(['--root', str(self.root), '--signatures', str(self.root / 'sig'), '--libraries', str(self.root / 'lib')])
        (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob); self.assertEqual(run(), 0)
        self.blob[0x100] ^= 1; (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob)
        self.both(data_sha256=T.hashlib.sha256(self.blob[0x100:0x110]).hexdigest())           # a line made to fit the disc
        self.assertEqual(self.found(), []); self.assertEqual(run(), 1)



class Sections(DataOnly):
    """The block that the code names is the data section of its own object, with a version word."""
    PAD, HOLE = bytes(4), [[4, 6]]
    def setUp(self):
        super().setUp(); self.library(DATA + self.PAD); self.block()

    def library(self, data, other=DATA[:4] + b'zz' + DATA[6:]):
        for release, part in (('460', data), ('470', other)):
            (self.root / 'lib' / release / 'LIB.LIB').write_bytes(library(('LIB', HEAD + b'\x02' + struct.pack('<H', len(part)) + part)))
    def given(self, end=0x110, holes=None, releases=('4.6', '4.7')): return [BASE + 0x100, BASE + end, '.data', list(releases), self.HOLE if holes is None else holes]
    def block(self, **k): self.write([dict(self.line(), sections=[T.section_of(self.line(), self.given(**k), self.root / 'lib')])])
    def both(self): pass

    def test_equal(self): self.assertEqual(self.found(), []); self.assertEqual(T.on_word(self.root, 'ovl'), ['LIB.OBJ: the 2 bytes 0x104..0x106 of its .data, left out of the comparison'])
    def test_each_data_byte(self):
        for at in range(16):
            self.blob[0x100 + at] ^= 1; found = self.found(); self.blob[0x100 + at] ^= 1
            self.assertEqual(found, [] if at in (4, 5) else ['ovl 0x100 LIB/LIB.OBJ .data: the data differ from the library'])
    def longer(self, end):
        self.blob[0x110:end] = b'g' * (end - 0x110); self.regions([(AT, len(CODE), 'sdk_asm'), (0x100, end - 0x100, 'sdk_data')])
        return dict(self.line(), data=[[BASE + 0x100, BASE + end, 'its table']])
    def test_longer_block(self):                             # the game's own data behind it, taken in the line and in the record
        self.write([self.longer(0x140)]); self.refused('0x100 LIB/LIB.OBJ .data: the object names no such block of data')
    def test_longer_block_with_its_section(self):
        line = self.longer(0x140); line['sections'][0][1] = BASE + 0x140; self.write([line]); self.refused('the data differ from the library')
        with self.assertRaisesRegex(ValueError, 'bytes, the block 64'): T.section_of(line, line['sections'][0], self.root / 'lib')
    def test_longer_block_without_a_section_is_listed(self):
        line = self.longer(0x140); del line['sections']; self.write([line])
        self.assertEqual(self.found(), []); self.assertEqual(T.on_word(self.root, 'ovl'), ['LIB.OBJ: the length of the data 0x100..0x140'])
    def test_shorter_block(self):
        with self.assertRaisesRegex(ValueError, 'bytes, the block 12'): self.block(end=0x10C)
        self.library(DATA + bytes(16))
        with self.assertRaisesRegex(ValueError, 'has 32 bytes, the block 16'): self.block(releases=['4.6'])
    def test_releases_differ(self):
        with self.assertRaisesRegex(ValueError, 'is not the same in these releases'): self.block(holes=[])
    def test_outside_is_listed(self):
        self.word(0x18, jump(0x8002D050)); self.write([dict(self.line(), outside=[[0x8002D050, 'Game', 'a reason']])])
        self.assertEqual(self.found(), []); self.assertIn('LIB.OBJ: Game at 0x8002D050, a reason', T.on_word(self.root, 'ovl'))
    def test_command(self):
        run = lambda: T.main(['--root', str(self.root), '--libraries', str(self.root / 'lib')])
        (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob); self.assertEqual(run(), 0)
        line = self.line(); line['sections'][0][4] = [[0, 16]]; line['sections'][0][5] = T.hashlib.sha256(bytes(16)).hexdigest()
        self.blob[0x100:0x110] = b'g' * 16; (self.root / 'work/disc/containers/OVL.BIN').write_bytes(self.blob); self.write([line])
        self.assertIn('the 16 bytes 0x100..0x110 of its .data, left out', T.on_word(self.root, 'ovl')[0])
    for name in ('test_line', 'test_another_size', 'test_no_record', 'test_nobody_reads_it', 'test_another_address', 'test_object_with_addresses'): locals()[name] = None
    del name



class Digests(unittest.TestCase):
    def test_no_digest_of_a_few_bytes(self):
        data = bytes(range(80)); of = lambda n: T.hashlib.sha256(data[:n]).hexdigest()
        self.assertEqual(T.digests(data, [0, 16, 40]), [of(40), of(40), of(80)])
        self.assertEqual(T.digests(data[:16], [0]), [of(16)])


class Executable(unittest.TestCase):
    """The library segments of the executable: objects of two libraries, each with an area of its own."""
    ONE = struct.pack('<8I', 0x3C048003, 0x24840000, 0x3C058003, 0x24A50010, jump(0x8002D820), 0, 0x03E00008, 0)
    TWO = struct.pack('<6I', 0x3C048003, 0x8C840020, 0x3C058003, 0x24A5D800 - 0x10000 & 0xFFFF | 0x24A50000, 0x03E00008, 0)

    def setUp(self):
        hold = tempfile.TemporaryDirectory(); self.addCleanup(hold.cleanup); self.root = Path(hold.name)
        for d in ('ledger', 'config', 'sig/400', 'baserom'): (self.root / d).mkdir(parents=True)
        self.yaml([(0x1000, 'asm, psyq/a/ONE'), (0x1020, 'asm, psyq/b/TWO'), (0x1038, 'c, game')])
        (self.root / 'config/slus_006.14.symbols.txt').write_text('')
        (self.root / 'ledger/containers.jsonl').write_text('')
        self.blob = bytearray(0x2000); self.blob[0x1000:0x1020] = self.ONE; self.blob[0x1020:0x1038] = self.TWO
        masks = lambda code, fields: ' '.join('??' if (i & ~3) in fields and i % 4 < fields[i & ~3] else '%02X' % b for i, b in enumerate(code))
        one = dict(name='ONE.OBJ', sig=masks(self.ONE, {0: 2, 4: 2, 8: 2, 12: 2, 16: 3}), labels=[dict(name='one', offset=0)])
        two = dict(name='TWO.OBJ', sig=masks(self.TWO, {0: 2, 4: 2, 8: 2, 12: 2}), labels=[dict(name='two', offset=0)])
        (self.root / 'sig/400/A.LIB.json').write_text(json.dumps([one])); (self.root / 'sig/400/TWO.OBJ.json').write_text(json.dumps([two]))   # the second is in no library
        spec = lambda foff, lib, obj, calls: dict(schema=T.SCHEMA, container='slus', foff=foff, vma=0x8002D800 + foff - 0x1000, library=lib, object=obj, releases=['4.0'], calls=calls, data=[])
        self.lines = [T.line_of(spec(0x1000, 'A', 'ONE.OBJ', ['two']), self.root / 'sig'), T.line_of(spec(0x1020, 'B', 'TWO.OBJ', ['one']), self.root / 'sig'),
                      self.area('A', 0x80030000, 0x80030010), self.area('B', 0x80030020, 0x80030020)]
        self.write()

    def area(self, library, *ends): return dict(schema=T.SCHEMA, container='slus', library=library, areas=[[*ends, 'data']])
    def yaml(self, parts):
        (self.root / 'config/slus_006.14.yaml').write_text('segments:\n  - type: code\n    start: 0x800\n    vram: 0x8002D000\n    subsegments:\n' + ''.join('      - [0x%x, %s]\n' % x for x in parts))
    def write(self, *lines): (self.root / T.LEDGER).write_text(''.join(json.dumps(x) + '\n' for x in of_disc(lines or self.lines, self.blob)))
    def found(self): return T.findings(self.root, 'slus', bytes(self.blob))
    def refused(self, words): found = self.found(); self.assertTrue(any(words in x for x in found), found)

    def test_equal(self): self.assertEqual(self.found(), [])                                # a call by the name that only the other line has, and a routine whose address is taken
    def test_own_copy_before_that_of_the_executable(self):
        (self.root / 'config/slus_006.14.symbols.txt').write_text('two = 0x8002D800; // type:func\n'); self.assertEqual(T.library_routines(self.root)['two'], 0x8002D800)
        self.assertEqual(self.found(), [])                                                  # the symbol stands at another place, the line of this program counts
    def test_each_segment_needs_an_object(self): self.write(*self.lines[:1], *self.lines[2:]); self.refused('covers the library range 0x1020..0x1038 at 0x1020')
    def test_first_words_of_an_object_kept_apart(self):
        self.yaml([(0x1000, 'bin'), (0x1008, 'asm, psyq/a/ONE'), (0x1020, 'asm, psyq/b/TWO'), (0x1038, 'c, game')]); self.refused('the object at 0x1000 is longer than its library range: 0x1000 is left out')
    def test_segment_longer_than_its_object(self): self.yaml([(0x1000, 'asm, psyq/a/ONE'), (0x103c, 'c, game')]); self.refused('at 0x1038')
    def test_fixed_byte(self): self.blob[0x1018] ^= 1; self.refused('0x1000 A/ONE.OBJ: a byte outside the address fields differs from the library in one')
    def test_address_in_the_area_of_another_library(self): self.blob[0x100C] = 0x20; self.refused('the data at +0xC leads to 0x80030020')
    def test_area_wider_than_the_code_leads(self): self.write(*self.lines[:2], self.area('A', 0x80030000, 0x80030014), self.lines[3]); self.refused('the area 0x80030000..0x80030014 of A does not end where its code leads')
    def test_area_of_nobody(self): self.write(*self.lines, self.area('C', 0x80030100, 0x80030104)); self.refused('the area 0x80030100..0x80030104 of C does not end')
    def test_areas_overlap(self): self.write(*self.lines[:2], self.area('A', 0x80030000, 0x80030020), self.lines[3]); self.refused('the area 0x80030020..0x80030020 of B overlaps one of A')
    def test_jump_into_an_area(self): struct.pack_into('<I', self.blob, 0x1010, jump(0x80030008)); self.refused('the jump at +0x10 leads to 0x80030008')
    def test_code_kept_apart_is_always_a_library(self):
        yaml = (Path(T.__file__).resolve().parent.parent / 'config/slus_006.14.yaml').read_text()
        self.assertEqual([x for x in __import__('re').findall(r'^\s*- \[0x[0-9a-fA-F]+, (asm[^\]]*)\]', yaml, 8) if not x.startswith('asm, psyq/')], [])
    def test_command(self):
        (self.root / 'baserom/slus_006.14').write_bytes(self.blob); run = lambda: T.main(['--root', str(self.root), '--signatures', str(self.root / 'sig')])
        self.assertEqual(run(), 0); self.blob[0x1018] ^= 1; (self.root / 'baserom/slus_006.14').write_bytes(self.blob); self.assertEqual(run(), 1)


if __name__ == '__main__':
    unittest.main()
