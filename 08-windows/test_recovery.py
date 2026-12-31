import unittest

from desk import exercise
from preflight import EDITION, fixture
from recovery_sim import SimulatedDevice
from test_preflight import IMAGE, DIGEST


class RecoveryTest(unittest.TestCase):
    def test_both_slots(self):
        for active, other in (("ota_0", "ota_1"), ("ota_1", "ota_0")):
            for clean in (False, True):
                self.assertEqual(exercise(dict(fixture(), slot=active), EDITION, DIGEST, IMAGE, clean), other)

    def test_lock_and_rollback(self):
        model = SimulatedDevice(EDITION, "ota_0", b"user data")
        for edition, digest in (("PRO", DIGEST), (EDITION, "0"*64)):
            with self.assertRaises(ValueError):
                model.stage(edition, digest, IMAGE)
        self.assertEqual(model.slots, {"ota_0": b"known good"})
        for result in (1, True):
            model.stage(EDITION, DIGEST, IMAGE, clean=True)
            with self.assertRaises(ValueError):
                model.stage(EDITION, DIGEST, IMAGE)
            if result is True:
                model.slots["ota_1"] = b"corrupt"
            self.assertEqual(model.boot(result), "ota_0")
            self.assertEqual(model.settings, b"user data")

    def test_bad_identity(self):
        for edition, slot in (("LITE", "ota_0"), (EDITION, "factory")):
            with self.assertRaises(ValueError):
                SimulatedDevice(edition, slot)
        with self.assertRaises(ValueError):
            exercise(dict(fixture(), chip="ESP32-C3"), EDITION, DIGEST, IMAGE)

    def test_interruption_cancels_clean_and_allows_retry(self):
        model = SimulatedDevice(EDITION, "ota_1", b"user data")
        for options in ({"clean": 1}, {"damage": "false"}, {"interrupt_after": True}):
            with self.assertRaises(ValueError):
                model.stage(EDITION, DIGEST, IMAGE, **options)
        self.assertEqual(model.slots, {"ota_1": b"known good"})
        for count in (0, IMAGE.stat().st_size - 1):
            model.stage(EDITION, DIGEST, IMAGE, interrupt_after=count, clean=True)
            self.assertEqual(model.boot(True), "ota_1")
            self.assertEqual(model.settings, b"user data")
        model.stage(EDITION, DIGEST, IMAGE)
        self.assertEqual(model.boot(True), "ota_0")
        self.assertEqual(model.settings, b"user data")
