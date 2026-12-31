"""Offline simulator greeting and pending QA export."""
import csv
from datetime import datetime, timezone
import re

from preflight import decode, identity, local


def unit(value):
    """The code printed on the case, or None before the factory writes it."""
    if value is None:
        return True
    if type(value) is not str or not re.fullmatch(r"JG-[0-9]{7}-[0-9]", value) or value[3:10] == "0000000":
        return False
    digits = [int(c) for c in value[3:10] + value[11]]
    # Luhn: from the right, double every second digit.
    return sum(sum(divmod(d * 2, 10)) if i % 2 else d for i, d in enumerate(reversed(digits))) % 10 == 0


def validate(device, stats):
    identity(device)
    if not unit(stats.get("unit")):
        raise ValueError("Expected a valid printed serial or none")
    expected = dict(protocol="proto_v1", op="diagnostics", edition=device["edition"],
                    serial=device["serial"], unit=stats.get("unit"), mac=mac(device),
                    flash_bytes=8388608, psram_bytes=0, free_heap=stats.get("free_heap"), simulation=True, hardware_tested=False)
    if (list(stats.items()) != list(expected.items())
            or any(type(stats[key]) is not int for key in ("flash_bytes", "psram_bytes", "free_heap"))
            or not 0 <= stats["free_heap"] < 2**32
            or stats["simulation"] is not True or stats["hardware_tested"] is not False):
        raise ValueError("Expected matching simulation diagnostics")
    return device, stats


def sample(device):
    return validate(device, dict(protocol="proto_v1", op="diagnostics", edition=device["edition"],
                                 serial=device["serial"], unit=None, mac=mac(device),
                                 flash_bytes=8388608, psram_bytes=0, free_heap=180000, simulation=True, hardware_tested=False))


def capture(stream):
    pair = validate(decode(stream.readline(513)), decode(stream.readline(513)))
    if stream.read(1):
        raise ValueError("Select exactly one identity and diagnostics pair")
    return pair


def mac(device):
    return ":".join(re.findall("..", identity(device)["serial"][-12:]))


def export(path, source, device, stats):
    validate(device, stats)
    if source not in ("Fixture", "Capture"):
        raise ValueError("Unknown source")
    local(path, ".csv")
    record = dict(export_utc=datetime.now(timezone.utc).isoformat(timespec="seconds"),
                  source=source, serial_id=device["serial"], unit=stats["unit"] or "NOT SET", edition=device["edition"],
                  chip=device["chip"], simulated_mac=mac(device),
                  firmware=device["firmware"], slot=device["slot"],
                  flash_bytes=stats["flash_bytes"], psram_bytes=stats["psram_bytes"],
                  free_heap=stats["free_heap"], simulation=True, hardware_tested=False,
                  qa_pass="PENDING")
    with path.open("x", newline="", encoding="utf-8-sig") as output:
        writer = csv.DictWriter(output, fieldnames=record)
        writer.writeheader()
        writer.writerow(record)
