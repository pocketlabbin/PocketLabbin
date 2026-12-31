import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from preflight import EDITION, SLOT_BYTES, ROOT, REVIEW, fixture, local, read_review, review_digest, verify

BUILD = ROOT / "build" / "target"
IMAGE = BUILD / "pocketpuh" / "firmware.bin"
DATA = IMAGE.read_bytes()
DIGEST = hashlib.sha256(DATA).hexdigest()


class PreflightTest(unittest.TestCase):
    def test_current(self):
        self.assertEqual(fixture()["edition"], EDITION)
        self.assertEqual(verify(EDITION, EDITION, DIGEST.upper(), IMAGE), len(DATA))

    def test_mismatch(self):
        for other in ("PRO", "LITE", "", "jaeger", None, "JAEGER "):
            for pair in [(other, EDITION), (EDITION, other), (other, other)]:
                with self.assertRaises(ValueError):
                    verify(*pair, DIGEST, IMAGE)
        for bad in ("", None, DIGEST[:-1], DIGEST + "\n", "f"*64, "z"*64):
            with self.assertRaises(ValueError):
                verify(EDITION, EDITION, bad, IMAGE)

    def test_files(self):
        with tempfile.TemporaryDirectory() as folder:
            for name, data in [("bad.txt", DATA), ("bad.bin", b""), ("big.bin", bytes(SLOT_BYTES+1))]:
                image = Path(folder) / name
                image.write_bytes(data)
                with self.assertRaises(ValueError):
                    verify(EDITION, EDITION, hashlib.sha256(data).hexdigest(), image)

    def test_windows_device_and_stream_names(self):
        for name in ("COM1.bin", "LPT².bin", "CON .bin", "file.bin:other.bin", "//server/share/fw.bin"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                local(Path(name), ".bin")

    def test_manifest_cannot_replace_pin(self):
        self.assertEqual(review_digest(REVIEW), DIGEST)
        review = read_review(REVIEW)
        review["pocketpuh"]["sha256"] = "0" * 64
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "other.json"
            path.write_text(json.dumps(review))
            self.assertEqual(read_review(path), review)
            with self.assertRaises(ValueError):
                review_digest(path)

    def test_malformed_build_records(self):
        review = read_review(REVIEW)
        raw = json.dumps(review)
        record = review["pocketpuh"]
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "malformed.json"
            for bad in [raw.replace('"bytes":', '"bytes": 0, "bytes":', 1),
                        raw.replace("test-joy", "unknown"), raw + " " * 4096, "[" * 2000,
                        raw.replace(DIGEST, review["test-jaeger"]["sha256"]),
                        json.dumps({"pocketpuh": record}), json.dumps(dict(review, unknown=True))]:
                path.write_text(bad)
                with self.assertRaises(ValueError):
                    read_review(path)
            for key, value in (("slot", float(SLOT_BYTES)), ("bytes", True), ("free", 0),
                               ("flash", 4194304), ("sha256", DIGEST.upper()), ("extra", 1)):
                path.write_text(json.dumps(dict(review, pocketpuh={**record, key: value})))
                with self.subTest(key=key), self.assertRaises(ValueError):
                    read_review(path)
