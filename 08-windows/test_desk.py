import io
import tempfile
import unittest
from pathlib import Path

import bench
from preflight import ROOT, fixture

CAPTURE = (ROOT / "build" / "JAEGER.jsonl").read_bytes()


class DeskTest(unittest.TestCase):
    def test_export(self):
        pair = bench.capture(io.BytesIO(CAPTURE))
        self.assertEqual(pair[0], fixture())
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "review.csv"
            bench.export(path, "Capture", *pair)
            record = path.read_text("utf-8-sig")
            for text in ("PENDING", "NOT SET", "12:34:56:78:9A:BC", "DEV-JAEGER-123456789ABC"):
                self.assertIn(text, record)
            with self.assertRaises(FileExistsError):
                bench.export(path, "Capture", *pair)

    def test_printed_serial(self):
        good = CAPTURE.replace(b'"unit":null', b'"unit":"JG-0000042-2"')
        self.assertEqual(bench.capture(io.BytesIO(good))[1]["unit"], "JG-0000042-2")
        for bad in (b'"JG-0000042-3"', b'"JG-0000000-0"', b'"JS-0000042-2"', b'"JG-42-2"', b'42', b'""'):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                bench.capture(io.BytesIO(CAPTURE.replace(b'"unit":null', b'"unit":' + bad)))

    def test_reject_unexpected_records(self):
        for bad in [CAPTURE[:-1], CAPTURE + b"\n", CAPTURE[::-1], b" " * 513 + CAPTURE,
                    CAPTURE.replace(b'{"protocol"', b'{"extra":0,"protocol"', 1),
                    CAPTURE.replace(b'{"protocol"', b'{"protocol":"proto_v1","protocol"', 1)]:
            with self.assertRaises(ValueError):
                bench.capture(io.BytesIO(bad))
        for old, new in [(b"JAEGER", b"LITE"), (b"DEV-", b"SIM-"), (b"identify", b"discover"),
                         (b"ESP32-S3", b"ESP32-C3"), (b"0.2.0-dev", b"unknown"),
                         (b"ota_0", b"ota_2"), (b"8388608", b"4194304"), (b"true", b"false"),
                         (b"false", b"0"), (b"ABC", b"DEF")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                bench.capture(io.BytesIO(CAPTURE.replace(old, new, 1)))
