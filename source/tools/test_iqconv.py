"""Offline conversion checks. Run python3 -B source/tools/test_iqconv.py."""
import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import numpy as np

spec = importlib.util.spec_from_file_location('iqconv', Path(__file__).with_name('iqconv.py'))
conv = importlib.util.module_from_spec(spec)
spec.loader.exec_module(conv)


class TestG2(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.path = Path(work.name)
        self.src = self.path / 'tone.cs16'
        self.out = self.path / 'radio-5658.bin'
        self.args = str(self.src), str(self.out)

    def test_phase_wrap_and_block_boundaries(self):
        # A constant phase ramp crosses 255, packet boundaries and the first
        # record boundary at different offsets. One step spans two samples.
        phase = (np.arange(8192 * 7) * 93 + 217).astype(np.uint8)
        blocks = [(part, 123) for part in np.split(phase, 7)]
        sibling = Path(str(self.out) + '.iqp')
        sibling.write_bytes(b'separate recording')
        with patch.object(conv, 'phase_blocks', return_value=iter(blocks)):
            conv.radio_g2(*self.args)
        self.assertEqual(sibling.read_bytes(), b'separate recording')
        expected = b''.join(struct.pack('<4I', 0x32474D46, seq, 11520, 0) +
                            bytes([186]) * 11520 for seq in range(2))
        self.assertEqual(self.out.read_bytes(), expected)

    def test_shifted_tone(self):
        # A 1.46 MHz tone shifted down 500 kHz advances 32 codes per G2 sample.
        for rate in (10000000, 20000000, 40000000):
            with self.subTest(rate=rate):
                t = np.arange(560000) / rate
                x = np.exp(2j * np.pi * 1460000 * t)
                np.rint(12000 * np.column_stack([x.real, x.imag])).astype('<i2').tofile(self.src)
                self.src.with_suffix('.json').write_text(json.dumps(dict(sample_rate=rate, shift_hz=500000)))
                conv.radio_g2(*self.args)
                data = self.out.read_bytes()
                self.assertEqual(len(data) % 11536, 0)
                self.assertGreater(len(data), 11536)
                for j in range(0, len(data), 11536):
                    self.assertEqual(struct.unpack_from('<4I', data, j), (0x32474D46, j // 11536, 11520, 0))
                    samples = np.frombuffer(data, 'i1', 11520, j + 16)
                    self.assertAlmostEqual(float(samples.mean()), 32, delta=.05)

    def test_short_and_interrupted_conversion(self):
        self.out.write_bytes(b'old')
        def failing():
            for _ in range(4): yield np.arange(8192, dtype=np.uint8), 1
            raise OSError('simulated interruption')
        for frames, error in ((iter([]), ValueError), (failing(), OSError)):
            with patch.object(conv, 'phase_blocks', return_value=frames), self.assertRaises(error):
                conv.radio_g2(*self.args)
            self.assertEqual(self.out.read_bytes(), b'old')
            self.assertEqual(list(self.path.iterdir()), [self.out])

    def test_input_and_metadata_are_preserved(self):
        for path in (self.src, self.src.with_suffix('.json')):
            path.write_bytes(b'original')
            for convert in (conv.analog, conv.radio_g2):
                with self.assertRaises(ValueError):
                    convert(str(self.src), str(path))
                self.assertEqual(path.read_bytes(), b'original')


if __name__ == '__main__':
    unittest.main()
