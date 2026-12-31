"""Memory-only trial and rollback. No hardware backend."""
from dataclasses import dataclass
from hashlib import sha256
from preflight import EDITION, verified_bytes


@dataclass
class SimulatedDevice:
    edition: str
    active: str
    settings: bytes = b"simulated settings"

    def __post_init__(self):
        self.validate()
        self.slots = {self.active: b"known good"}
        self.pending = None

    def validate(self):
        if self.edition != EDITION or self.active not in ("ota_0", "ota_1"):
            raise ValueError("Unrecognized device")

    def stage(self, release, digest, path, *, interrupt_after=None, damage=False, clean=False):
        self.validate()
        if self.pending is not None:
            raise ValueError("Trial outstanding")
        if type(clean) is not bool or type(damage) is not bool:
            raise ValueError("Expected boolean simulation options")
        data = bytearray(verified_bytes(self.edition, release, digest, path))
        other = "ota_1" if self.active == "ota_0" else "ota_0"
        if interrupt_after is not None:
            if type(interrupt_after) is not int or not 0 <= interrupt_after < len(data):
                raise ValueError("Invalid interruption point")
            self.slots[other] = bytes(data[:interrupt_after])
            return "interrupted"
        if damage:
            data[-1] ^= 1
        self.slots[other] = bytes(data)
        if sha256(self.slots[other]).hexdigest() != digest.lower():
            raise ValueError("Copy verification failed")
        self.pending = (other, digest.lower(), clean is True)
        return "trial"

    def boot(self, diagnostics_passed=False):
        self.validate()
        if self.pending:
            slot, digest, clean = self.pending
            self.pending = None
            if (diagnostics_passed is True and slot != self.active
                    and sha256(self.slots.get(slot, b"")).hexdigest() == digest):
                self.active = slot
                if clean:
                    self.settings = b""
        return self.active
