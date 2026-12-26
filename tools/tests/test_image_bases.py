"""The base of a linked image against the addresses in its own bytes (tools/lint/image_bases.py)."""
import json, struct, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lint'))
import image_bases as B  # noqa: E402

LUI, ADDIU, LW, JR = 15 << 26, 9 << 26, 35 << 26, 0x03E00008


def words(*w):
    return struct.pack('<%dI' % len(w), *w)


class Bases(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(); self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'config/link/town').mkdir(parents=True); (self.root / 'work/disc/containers').mkdir(parents=True)
        self.disc = bytearray(0x20000)

    def image(self, name, foff, vma, body, size=0x100):
        self.disc[foff:foff + len(body)] = body
        (self.root / 'work/disc/containers/TOWN_TOWN.BIN').write_bytes(self.disc)
        (self.root / 'config/link/town' / (name + '.json')).write_text(json.dumps(dict(
            container='town', foff=hex(foff), size=hex(size), vma=hex(vma), entries=[dict(row='town/f', foff=hex(foff), vma=hex(vma), size=16)])))

    def kinds(self):
        return {f.stem: kind for kind, f, *_ in B.survey(self.root)}

    def test_built_address(self):
        """a negative low half borrows from the high half; a register that is written again holds no high half"""
        self.assertEqual(B.built(words(LUI | 2 << 16 | 0x8071, ADDIU | 2 << 21 | 2 << 16 | 0xFFF0, LW | 2 << 21 | 3 << 16 | 4)), [0x8070FFF0])

    def test_code_and_data(self):
        self.image('right', 0x1000, 0x80700000, words(LUI | 2 << 16 | 0x8070, LW | 2 << 21 | 3 << 16 | 0x20, JR, 0))
        self.image('wrong_code', 0x2000, 0x80700000, words(LUI | 2 << 16 | 0xA070, LW | 2 << 21 | 3 << 16 | 0x20, JR, 0))
        self.image('wrong_data', 0x3000, 0x80700000, words(JR, 0, 0, 0, 0xA0700010))
        self.image('both', 0x4000, 0x80700000, words(LUI | 2 << 16 | 0x8070, LW | 2 << 21 | 3 << 16 | 0x20, JR, 0, 0xA0700010))
        self.assertEqual(self.kinds(), dict(right='confirmed', wrong_code='contradicted', wrong_data='contradicted', both='mixed'))
        self.assertEqual(B.main(['--root', str(self.root)]), 1)

    def test_an_address_outside_the_image_says_nothing(self):
        self.image('other', 0x1000, 0x80700000, words(LUI | 2 << 16 | 0xA071, LW | 2 << 21 | 3 << 16 | 0x20, JR, 0))
        self.assertEqual(self.kinds(), dict(other='not shown')); self.assertEqual(B.main(['--root', str(self.root)]), 0)

    def test_beside_a_confirmed_image(self):
        self.image('right', 0x1000, 0x80700000, words(LUI | 2 << 16 | 0x8070, LW | 2 << 21 | 3 << 16 | 0x20, JR, 0))
        self.image('near', 0x1200, 0x80700200, words(JR, 0, 0, 0))
        self.image('far', 0x11000, 0x80710000, words(JR, 0, 0, 0))
        self.image('shifted', 0x1400, 0x80800000, words(JR, 0, 0, 0))
        self.assertEqual(self.kinds(), dict(right='confirmed', near='beside', far='not shown', shifted='not shown'))


if __name__ == '__main__':
    unittest.main()
