"""overlay_native_allocations.py: constants without a symbol, the initialisers of a routine's locals (slot kind local_constants)."""
import copy, json, sys, types, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools/gate'))
import overlay_native_allocations as Z


def held():
    """The recorded modules with such constants, each with the first allocation that has them."""
    for m in json.loads((ROOT/'config/overlays/modules.json').read_text())['modules']:
        for i, a in enumerate(m.get('allocations', [])):
            if any(Z.unnamed(s) for s in a.get('slots', [])):
                yield m, i
                break


class Records(unittest.TestCase):
    def setUp(self):
        self.all = list(held())
        self.assertTrue(self.all)
        self.m, self.i = copy.deepcopy(self.all[0][0]), self.all[0][1]
        self.a = self.m['allocations'][self.i]
        self.slot = next(s for s in self.a['slots'] if Z.unnamed(s))

    def refuse(self, words, *more):
        with self.assertRaisesRegex(ValueError, words):
            Z.validate(self.m, ROOT, *more)

    def test_the_recorded_ones_are_valid(self):
        for m, _ in self.all:
            Z.validate(m, ROOT)

    def test_consumer(self):
        for wrong in ([], ['func_00000000'], self.slot['consumers'] * 2, 'func'):
            self.slot['consumers'] = wrong
            self.refuse('complete-member consumers')

    def test_no_name_beside_the_kind(self):
        self.slot['symbol'] = 'D_80000000'
        self.refuse('complete-member consumers')

    def test_place_in_the_section(self):
        self.slot['offset'] += 4
        self.refuse('order/alignment')

    def test_the_source_is_in_the_fingerprint(self):
        self.m['review_inputs'] = [p for p in self.m['review_inputs'] if p != self.slot['source']]
        self.refuse('fingerprinted')

    def test_another_load_record(self):
        rec = lambda lo, hi: dict(foff_start=hex(lo), foff_end=hex(hi))
        a = self.a
        near = rec(a['foff'] + a['size'], a['foff'] + a['size'] + 0x100000)       # holds the code, not the constants
        code = [x for x in self.m['allocations'] if x['section'] == '.text.*'][0]
        if not int(near['foff_start'], 0) <= code['foff'] < int(near['foff_end'], 0):
            near = rec(code['foff'], code['foff'] + code['size'])
        self.refuse('outside proven', near)
        self.refuse('outside proven', near, [rec(a['foff'] + 4, a['foff'] + a['size'])])      # not the whole of them
        Z.validate(self.m, ROOT, near, [rec(a['foff'], a['foff'] + a['size'])])


class Views(unittest.TestCase):
    """Both objects have to read the constants from the routine that the record names."""
    def view(self, *kinds, at=4, target='.rodata', genuine=False):
        text, data = ('.text', '.rdata') if genuine else ('.text.f', '.rodata')
        obj = types.SimpleNamespace(sections={text: bytes(16), data: bytes([1, 0, 0, 0])}, relocs=[], symbols={}, unknown=[])
        return types.SimpleNamespace(funcs={'f': (text, 0, 16)}, rel={(text, at + 4 * i): (k, ('sec', target, 0)) for i, k in enumerate(kinds)}, obj=obj)

    def check(self, ma, ge):
        slot = dict(kind=Z.CONSTANTS, offset=0, size=4, consumers=['f'], source='f.c')
        Z.check_views(dict(allocation_model='separated-literal-allocations-v1', members=[dict(function='f', size=16)],
                           allocations=[dict(section='.text.*', size=16), dict(section='.rodata', size=4, slots=[slot])]), ma, ge, {})

    def test_read_by_both(self):
        self.check(self.view('HI16', 'LO16'), self.view('HI16', 'LO16', genuine=True))

    def test_not_read(self):
        for bad in (dict(), dict(kinds=['HI16']), dict(kinds=['HI16', 'LO16'], at=32), dict(kinds=['HI16', 'LO16'], target='.data')):
            for side in (False, True):
                views = [self.view(*(bad.get('kinds', []) if g == side else ['HI16', 'LO16']), genuine=g, **{k: v for k, v in bad.items() if g == side and k != 'kinds'}) for g in (False, True)]
                with self.assertRaisesRegex(ValueError, 'not read by their consumer'):
                    self.check(*views)


if __name__ == '__main__':
    unittest.main()
