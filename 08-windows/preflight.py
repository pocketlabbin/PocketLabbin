"""Offline Jäger development build checks. No device access."""
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(getattr(sys, "_MEIPASS", Path(__file__).resolve().parents[1] / "firmware"))
FIXTURES = ROOT / "protocol" / "fixtures.jsonl"
REVIEW = ROOT / "build" / "image-review.json"
EDITION = "JAEGER"
SLOT_BYTES = 0x300000
REQUEST = {"protocol": "proto_v1", "op": "identify"}


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate field")
        result[key] = value
    return result


def decode(line):
    record = json.loads(line.decode("ascii"), object_pairs_hook=unique)
    if (len(line) > 512 or not isinstance(record, dict)
            or json.dumps(record, separators=(",", ":")).encode() + b"\n" != line):
        raise ValueError("Expected a compact LF-terminated frame")
    return record


def identity(record):
    serial = record.get("serial")
    expected = dict(REQUEST, edition=EDITION, serial=serial, firmware="0.2.0-dev",
                    chip="ESP32-S3", slot=record.get("slot"))
    if (list(record.items()) != list(expected.items())
            or record["slot"] not in ("ota_0", "ota_1")
            or not isinstance(serial, str) or not re.fullmatch(r"DEV-JAEGER-[A-F0-9]{12}", serial)):
        raise ValueError("Expected a JAEGER development identity")
    return record


def fixture(file=FIXTURES):
    # The remaining lines cover other independent protocol tests.
    with file.open("rb") as stream:
        if list(decode(stream.readline(513)).items()) != list(REQUEST.items()):
            raise ValueError("Expected identify request")
        return identity(decode(stream.readline(513)))


def check_development(data):
    flash = 0x3F
    if (len(data) < 80 or data[0] != 0xE9 or not 1 <= data[1] <= 16 or data[2] != 2
            or data[12:14] != b"\x09\0" or data[23] != 1):
        raise ValueError("Expected an ESP32-S3 development application")
    if data[3] != flash:
        raise ValueError("Flash profile does not match JAEGER")
    if hashlib.sha256(data[:-32]).digest() != data[-32:]:
        raise ValueError("Embedded image digest mismatch")
    offset, checksum = 24, 0xEF
    for _ in range(data[1]):
        if offset + 8 > len(data) - 33:
            raise ValueError("Truncated segment header")
        size = int.from_bytes(data[offset+4:offset+8], "little")
        offset += 8
        if offset + size > len(data) - 33:
            raise ValueError("Truncated segment")
        for byte in data[offset:offset+size]:
            checksum ^= byte
        offset += size
    if ((offset | 15) != len(data) - 33 or any(data[offset:-33])
            or checksum != data[-33]):
        raise ValueError("Invalid image padding or checksum")
    payload = data[32:offset]
    if (not payload.startswith(b"\x32\x54\xcd\xab")
            or not all(marker in payload for marker in
                       (b"JAEGER\0", b"DEV-JAEGER-", b"proto_v1", b"0.2.0-dev"))):
        raise ValueError("Expected the JAEGER development application")


def local(path, suffix):
    parts = path.parts[1:] if path.anchor else path.parts
    if (path.is_reserved() or path.drive.startswith("\\\\") or path.suffix.lower() != suffix
            or any(":" in part or re.fullmatch(
                r"CON|NUL|AUX|PRN|CONIN\$|CONOUT\$|(?:COM|LPT)[\d¹²³]+",
                part.split(".")[0].rstrip(), re.I) for part in parts)):
        raise ValueError("Choose a local " + suffix + " file")


def read_review(path):
    """Validate the four-target record emitted by firmware/tests/partitions.cjs."""
    local(path, ".json")
    with path.open("rb") as stream:
        raw = stream.read(4097)
    if len(raw) > 4096:
        raise ValueError("Build record too large")
    try:
        review = json.loads(raw.decode("utf-8"), object_pairs_hook=unique)
    except RecursionError as error:
        raise ValueError("Invalid build record") from error
    if not isinstance(review, dict) or set(review) != {"pocketpuh", "test-jaeger", "test-joy", "test-rfid"}:
        raise ValueError("Expected the four current firmware targets")
    hashes = set()
    for name, row in review.items():
        brick = name in ("test-joy", "test-rfid")
        slot = 0x140000 if brick else SLOT_BYTES
        if (not isinstance(row, dict) or set(row) != {"bytes", "flash", "slot", "free", "sha256"}
                or any(type(row[key]) is not int for key in ("bytes", "flash", "slot", "free"))
                or row["flash"] != (4194304 if brick else 8388608) or row["slot"] != slot
                or not 256 < row["bytes"] <= slot or row["free"] != slot - row["bytes"]
                or not isinstance(row["sha256"], str) or not re.fullmatch("[0-9a-f]{64}", row["sha256"])
                or row["sha256"] in hashes):
            raise ValueError("Invalid or ambiguous build record")
        hashes.add(row["sha256"])
    return review


def review_digest(path):
    # The selected manifest supplies the text field only. It cannot replace the pin.
    review = read_review(path)
    if review != read_review(REVIEW):
        raise ValueError("Build record differs from this simulator build")
    return review["pocketpuh"]["sha256"]


def verified_bytes(device, release_edition, digest, image):
    if device != EDITION or release_edition != EDITION:
        raise ValueError("Device and application must both be JAEGER")
    if not isinstance(digest, str) or not re.fullmatch("[0-9a-fA-F]{64}", digest):
        raise ValueError("Enter all 64 hexadecimal SHA-256 characters")
    local(image, ".bin")
    if not image.is_file():
        raise ValueError("Choose a local application file")
    with image.open("rb") as stream:
        data = stream.read(SLOT_BYTES + 1)
    if not data or len(data) > SLOT_BYTES:
        raise ValueError("Empty image or over the OTA slot limit")
    if hashlib.sha256(data).hexdigest() != digest.lower():
        raise ValueError("SHA-256 mismatch")
    check_development(data)
    # Pin to the reviewed application, excluding even structurally valid test builds.
    expected = read_review(REVIEW)["pocketpuh"]
    if expected["bytes"] != len(data) or expected["sha256"] != digest.lower():
        raise ValueError("Application differs from this simulator build")
    return data


def verify(*args):
    return len(verified_bytes(*args))
