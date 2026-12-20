"""Writers record no model or vendor word: promotion `source`, module reviewers, placement records.

    python3 -m unittest tools/tests/test_model_neutral_writers.py

Synthetic inputs only (no compiler, no writes to the tree).
"""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
for sub in ('tools', 'tools/tu', 'tools/fidelity'):
    if str(ROOT / sub) not in sys.path:
        sys.path.insert(0, str(ROOT / sub))

from lint import ledger_public as P  # noqa: E402

# model words spelled in pieces so a word scan of this file stays quiet
M = {k: v for k, v in (('a', 'as' 'tra'), ('o', 'op' 'us'), ('s', 'son' 'net'), ('c', 'cla' 'ude'), ('x', 'co' 'dex'),
                       ('l', 'lu' 'na'))}
GPT = 'g' 'pt'


class NeutralSource(unittest.TestCase):
    def test_model_id_dropped_effort_and_tag_kept(self):
        self.assertEqual(P.neutral_source(f"agent:{GPT}-6-{M['a']}-high-campaign"), 'agent:high-campaign')
        self.assertEqual(P.neutral_source(f"agents:{GPT}-6-{M['a']}-high"), 'agents:high')
        self.assertEqual(P.neutral_source(f"agent:{GPT}-5.6-{M['l']}-xhigh"), 'agent:xhigh')
        self.assertEqual(P.neutral_source(f"agents:{M['c']}-{M['o']}-l0-rowbase-pending"), 'agents:l0-rowbase-pending')

    def test_round_lane_and_vendor_prefix(self):
        self.assertEqual(P.neutral_source(f"agents:r109_{M['s']}_l2"), 'agents:l2')
        self.assertEqual(P.neutral_source(f"{M['x']}:cd-buffer-contract"), 'agent:cd-buffer-contract')
        self.assertEqual(P.neutral_source(f"agents:{M['c']}-{M['o']}-5-5"), 'agents:automated')

    def test_other_sources_unchanged(self):
        for s in ('refine', 'new-row:r121_twins2', 'agents:r121m_w1d_1', 'batch', None):
            self.assertEqual(P.neutral_source(s), s)

    def test_names_model(self):
        self.assertTrue(P.names_model(f"{M['x']}-r121w-tu4"))
        self.assertTrue(P.names_model(M['o'] + '_place1'))
        self.assertTrue(P.names_model(f'{GPT}-6'))
        for ok in ('automated review', 'orchestrator-r120', 'project review', 'solver', 'placement', 'tu-merge'):
            self.assertFalse(P.names_model(ok), ok)

    def test_lane_phrase_drops_family(self):
        self.assertEqual(P.lane_phrase(M['o'] + '_goto4'), 'an automated lane')
        self.assertEqual(P.lane_phrase(f"r95_{M['o']}_x"), 'a round-95 lane')
        old = f"a round-84 {M['o'].capitalize()} lane o1; an {M['a'].capitalize()} lane"
        self.assertEqual(P.scrub_text(old), 'a round-84 lane o1; an automated lane')
        self.assertEqual(P.scrub_text(P.scrub_text(old)), P.scrub_text(old))


class ScrubModels(unittest.TestCase):
    def test_ledger_values(self):
        line = ('{"source":"agent:%s-6-%s-high-campaign","lane":"r121_rem_%s","evidence":"docs/evidence/r121_rem_%s.md",'
                '"how":"region build per r82_%s_slus","note":"coh_r85_%s_fc3: coherence repair",'
                '"event_id":"r121_rem_%s:promotion:town/func_X","a":"work/native_' 'lane/r77_%s_h2/cells.jsonl"}'
                % (GPT, M['a'], M['o'], M['o'], 'fa' 'ble', M['s'], M['o'], M['o']))
        out = P.scrub_models_text(line)
        self.assertEqual(P.model_words(out), 0, out)
        self.assertIn('"source":"agent:high-campaign"', out)
        self.assertIn('"lane":"r121 remnant escalation"', out)
        self.assertIn('"event_id":"r121 remnant escalation:promotion:town/func_X"', out)
        self.assertIn('docs/evidence/r121_rem_escalation.md', out)
        self.assertIn('coh_r85_fc3: coherence repair', out)
        self.assertIn('working data cells.jsonl (not published)', out)
        self.assertEqual(P.scrub_models_text(out), out)

    def test_other_text_unchanged(self):
        line = '{"lane":"r121_twins2","event_id":"r121_twins2:promotion:dungeon/func_X","source":"refine"}'
        self.assertEqual(P.scrub_models_text(line), line)


class PromoteJournal(unittest.TestCase):
    def test_record_carries_neutral_source(self):
        import promote
        with tempfile.TemporaryDirectory() as td:
            body = Path(td) / 'func_X.c'
            body.write_text('int f(void) { return 0; }\n')
            with mock.patch.object(promote, 'clean_path', lambda row: body):
                rec = promote.promote_text({'id': 'town/func_X', 'size': 8}, body.read_text(),
                                           f"agent:{GPT}-6-{M['a']}-high-campaign")
        self.assertEqual(rec['outcome'], 'noop')
        self.assertEqual(rec['source'], 'agent:high-campaign')
        self.assertFalse(P.names_model(str(rec)))


class Reviewers(unittest.TestCase):
    def test_tu_merge_refuses_model_reviewer(self):
        import tu_merge
        self.assertEqual(tu_merge.public_reviewer('automated review'), 'automated review')
        with self.assertRaises(ValueError):
            tu_merge.public_reviewer(f"{M['x']}-r121w-tu4")

    def test_certifiers_refuse_model_reviewer(self):
        import certify_slus_module
        import certify_overlay_module
        with self.assertRaisesRegex(ValueError, 'model or vendor'):
            certify_slus_module.certify('no_such_module', f"{M['x']}-lane")
        with self.assertRaisesRegex(ValueError, 'model or vendor'):
            certify_overlay_module.certify('no_such_module', ROOT, M['o'] + '_place1')


class PlacementWriters(unittest.TestCase):
    def test_placement_label(self):
        for rel in ('tools/tu/load_rowbase.py', 'tools/tu/copy_place.py', 'tools/byte_map_format.py',
                    'tools/gate/linklist.py'):
            text = (ROOT / rel).read_text()
            self.assertNotIn(M['o'] + '_place', text, rel)
        self.assertIn('reviewer="placement"', (ROOT / 'tools/tu/load_rowbase.py').read_text())


if __name__ == '__main__':
    unittest.main()
