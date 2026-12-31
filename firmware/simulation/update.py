"""Item 108. Host memory only. No device, flash or network backend."""
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "08-windows"))
import preflight as desk

SLOTS = ("ota_0", "ota_1")


@dataclass(frozen=True)
class Approval:
    """Injected by the trusted host harness, never extracted from a candidate."""
    length: int
    digest: str

    def __post_init__(self):
        if (type(self.length) is not int or not 256 < self.length <= desk.SLOT_BYTES
                or type(self.digest) is not str or not re.fullmatch("[0-9a-f]{64}", self.digest)):
            raise ValueError("Bad approval")

    @classmethod
    def reviewed_build(cls):
        row = desk.read_review(desk.REVIEW)["pocketpuh"]
        return cls(row["bytes"], row["sha256"])

    def matches(self, image):
        return (type(image) is bytes and len(image) == self.length
                and sha256(image).hexdigest() == self.digest)


@dataclass(frozen=True)
class Trial:
    token: object
    slot: str
    clean: bool


class Update:
    """Model atomic metadata transitions and arbitrary breaks in the copy."""
    def __init__(self, identity, approval, baseline, settings=b"preferences"):
        if type(identity) is not dict:
            raise ValueError("Expected a decoded identity")
        self.active = desk.identity(identity)["slot"]
        if type(approval) is not Approval or type(settings) is not bytes:
            raise ValueError("Expected trusted approval and settings bytes")
        if type(baseline) is not bytes or not 256 < len(baseline) <= desk.SLOT_BYTES:
            raise ValueError("Expected known-good application")
        desk.check_development(baseline)
        self._approval = approval
        self.settings = settings
        self._slots = {self.active: baseline}
        self._confirmed = {self.active: Approval(len(baseline), sha256(baseline).hexdigest())}
        self._trial = None
        self.phase = "stable"

    @property
    def running(self):
        if self.phase == "recovery":
            return None
        return self._trial.slot if self.phase == "testing" else self.active

    def damage(self, slot):
        """Inject one persistent byte error in a simulated slot."""
        data = self._slots[slot]
        if not data:
            raise ValueError("Empty slot")
        self._slots[slot] = data[:-1] + bytes([data[-1] ^ 1])

    def _good(self, slot):
        return slot in self._confirmed and self._confirmed[slot].matches(self._slots.get(slot))

    def stage(self, image, *, clean=False, interrupt=None, corrupt_copy=False):
        if self.phase != "stable" or not self._good(self.active):
            raise ValueError("Need a stable confirmed application")
        if type(clean) is not bool or type(corrupt_copy) is not bool:
            raise ValueError("Expected explicit booleans")
        if not self._approval.matches(image):
            raise ValueError("Unapproved image")
        desk.check_development(image)
        if interrupt is not None and (type(interrupt) is not int or not 0 <= interrupt <= len(image)):
            raise ValueError("Bad interruption offset")
        target = SLOTS[1-SLOTS.index(self.active)]
        self._confirmed.pop(target, None)
        self._slots[target] = image[:interrupt]
        if interrupt is not None:
            return "interrupted"  # Even a complete copy lacks committed trial metadata.
        if corrupt_copy:
            self.damage(target)
        if not self._approval.matches(self._slots[target]):
            raise ValueError("Copy mismatch")
        # Distinct even across simulations that restart with the same identity.
        self._trial = Trial(object(), target, clean)
        self.phase = "pending"
        return self.phase

    def _rollback(self):
        self._trial = None
        for slot in (self.active, *SLOTS):
            if self._good(slot):
                self.active = slot
                self.phase = "stable"
                return
        self.phase = "recovery"

    def boot(self):
        """Return a fresh confirmation ticket only on the first trial boot."""
        if self.phase == "recovery":
            return None
        trial = self._trial
        if (self.phase == "pending" and self._good(self.active)
                and trial.slot != self.active and self._approval.matches(self._slots.get(trial.slot))):
            self.phase = "testing"
            return trial.token
        self._rollback()
        return None

    def confirm(self, token, *, diagnostics_passed=False):
        trial = self._trial
        if self.phase != "testing" or token is not trial.token:
            return False
        if (diagnostics_passed is not True or not self._good(self.active)
                or not self._approval.matches(self._slots.get(trial.slot))):
            self._rollback()
            return False
        self.active = trial.slot
        self._confirmed[self.active] = self._approval
        if trial.clean:
            self.settings = b""
        self._trial = None
        self.phase = "stable"
        return True
