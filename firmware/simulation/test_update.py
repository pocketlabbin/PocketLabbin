import csv
from hashlib import sha256
import unittest
from update import Approval, Update, SLOTS, desk


def fixture(n):
    # Synthetic single-segment application matching the desktop structural checks.
    payload = bytearray(256)
    markers = b"\x32\x54\xcd\xabJAEGER\0DEV-JAEGER- proto_v1 0.2.0-dev"
    payload[:len(markers)] = markers
    payload[-1] = n
    data = bytearray(32)
    data[:4] = bytes([233, 1, 2, 63])
    data[12] = 9
    data[23] = 1
    data[28:] = len(payload).to_bytes(4, "little")
    checksum = 239
    for b in payload:
        checksum ^= b
    data += payload + bytes(15) + bytes([checksum])
    return bytes(data) + sha256(data).digest()


old, new = fixture(1), fixture(2)
approved = Approval(len(new), sha256(new).hexdigest())


def device(slot="ota_0"):
    return Update(dict(desk.fixture(), slot=slot), approved, old)


class Tests(unittest.TestCase):
    def test_limits(self):
        with open("pocketpuh.csv", encoding="ascii") as f:
            apps = [(a, int(e, 0)) for a,b,c,d,e in csv.reader(f) if b == "app"]
        self.assertEqual(apps, [(s, desk.SLOT_BYTES) for s in SLOTS])
        for args in [(True,"0"*64),(0,"0"*64),(desk.SLOT_BYTES+1,"0"*64),(512,"invalid")]:
            self.assertRaises(ValueError, Approval, *args)
        self.assertRaises(ValueError, device, "factory")
        self.assertRaises(ValueError, Update, None, approved, old)
        self.assertRaises(ValueError, Update, dict(desk.fixture(),edition="PRO"), approved, old)

    def test_integrity(self):
        d = device()
        for bad in [old,new[:-1],new+b"x",new[::-1],bytearray(new),b""]:
            self.assertRaises(ValueError,d.stage,bad)
        self.assertRaises(ValueError,d.stage,new,clean=1)
        self.assertRaises(ValueError,d.stage,new,corrupt_copy=True)
        self.assertIsNone(d.boot())
        self.assertEqual(d.running,"ota_0")
        for i in (0,3,12,32,-33):
            b = bytearray(new)
            b[i] ^= 1
            b[-32:] = sha256(b[:-32]).digest()
            invalid = Update(desk.fixture(), Approval(len(b),sha256(b).hexdigest()),old)
            self.assertRaises(ValueError,invalid.stage,bytes(b))

    def test_power_loss(self):
        for initial in SLOTS:
            d = device(initial)
            for offset in range(len(new)+1):
                self.assertEqual(d.stage(new,clean=True,interrupt=offset),"interrupted")
                self.assertIsNone(d.boot())
                self.assertEqual((d.running,d.settings),(initial,b"preferences"))
            d.stage(new,clean=True)
            self.assertRaises(ValueError,d.stage,new)
            token = d.boot()
            self.assertNotEqual(d.running,initial)
            self.assertRaises(ValueError,d.stage,new)
            d.boot()
            self.assertEqual((d.running,d.settings),(initial,b"preferences"))
            d.stage(new)
            fresh = d.boot()
            self.assertFalse(d.confirm(token,diagnostics_passed=True))
            self.assertTrue(d.confirm(fresh,diagnostics_passed=True))
            self.assertFalse(d.confirm(fresh,diagnostics_passed=True))
            self.assertEqual(d.settings,b"preferences")
            d.stage(new,clean=True)
            self.assertTrue(d.confirm(d.boot(),diagnostics_passed=True))
            self.assertEqual((d.active,d.settings),(initial,b""))

    def test_ticket_isolation(self):
        a, b = device(), device()
        for d in (a, b):
            d.stage(new, clean=True)
        first, second = a.boot(), b.boot()
        for wrong in (first, None, 1, True):
            self.assertFalse(b.confirm(wrong, diagnostics_passed=True))
            self.assertEqual((b.phase, b.settings), ("testing", b"preferences"))
        self.assertTrue(b.confirm(second, diagnostics_passed=True))
        self.assertEqual(b.settings, b"")

    def test_lost_fallback(self):
        for initial in SLOTS:
            for testing in (False, True):
                d = device(initial)
                d.stage(new, clean=True)
                token = d.boot() if testing else None
                d.damage(initial)
                if testing:
                    self.assertFalse(d.confirm(token, diagnostics_passed=True))
                else:
                    self.assertIsNone(d.boot())
                self.assertEqual((d.phase, d.running, d.settings), ("recovery", None, b"preferences"))
                # Even flipping the same bit back cannot clear the recovery latch.
                d.damage(initial)
                self.assertIsNone(d.boot())
                self.assertEqual(d.phase, "recovery")

    def test_overwritten_slot_cannot_return(self):
        d = device()
        d.stage(new)
        self.assertTrue(d.confirm(d.boot(), diagnostics_passed=True))
        # A complete copy without pending metadata is not a confirmed fallback.
        d.stage(new, interrupt=len(new))
        d.damage(d.active)
        self.assertIsNone(d.boot())
        self.assertEqual((d.phase, d.running), ("recovery", None))

    def test_recovery(self):
        for reason in ("pending","testing","failed","nonboolean"):
            d=device()
            d.stage(new,clean=True)
            if reason=="pending":
                d.damage("ota_1")
            token=d.boot()
            if reason=="testing":
                d.damage("ota_1")
            self.assertFalse(d.confirm(token,diagnostics_passed={"failed":False,"nonboolean":1}.get(reason,True)))
            self.assertEqual((d.phase,d.running,d.settings),("stable","ota_0",b"preferences"))
        d=device()
        d.stage(new)
        self.assertTrue(d.confirm(d.boot(),diagnostics_passed=True))
        d.damage("ota_1")
        d.boot()
        self.assertEqual(d.running,"ota_0")
        d.damage("ota_0")
        d.boot()
        self.assertIsNone(d.running)
        self.assertEqual(d.phase,"recovery")
        self.assertRaises(ValueError,d.stage,new)

    @unittest.skipUnless(desk.REVIEW.exists(), "Run firmware build for local image check")
    def test_reviewed_build(self):
        d=Update(desk.fixture(),Approval.reviewed_build(),old)
        for name in ("test-jaeger","test-joy","test-rfid","pocketpuh"):
            data=(desk.ROOT/"build"/"target"/name/"firmware.bin").read_bytes()
            if name!="pocketpuh":
                self.assertRaises(ValueError,d.stage,data)
            else:
                d.stage(data)
                self.assertTrue(d.confirm(d.boot(),diagnostics_passed=True))


if __name__=="__main__":
    unittest.main()
