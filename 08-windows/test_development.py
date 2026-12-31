import hashlib
import tempfile
import unittest
from pathlib import Path

from preflight import EDITION, verify
from test_preflight import BUILD, DATA, IMAGE


class DevelopmentTest(unittest.TestCase):
    def reject(self, image):
        with self.assertRaises(ValueError):
            verify(EDITION, EDITION, hashlib.sha256(image.read_bytes()).hexdigest(), image)

    def test_wrong_targets(self):
        for target in ("test-jaeger", "test-joy", "test-rfid"):
            self.reject(BUILD / target / "firmware.bin")
        for name in ("bootloader.bin", "partitions.bin"):
            self.reject(IMAGE.with_name(name))

    def test_structural_damage_and_rehashed_header(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "bad.bin"
            for data in (DATA[:-1], DATA[:50], DATA + bytes(16)):
                path.write_bytes(data)
                self.reject(path)
            for index in (0, 1, 2, 3, 4, 12, 23, 31, 1000, -33):
                data = bytearray(DATA)
                data[index] ^= 1
                data[-32:] = hashlib.sha256(data[:-32]).digest()
                path.write_bytes(data)
                self.reject(path)
