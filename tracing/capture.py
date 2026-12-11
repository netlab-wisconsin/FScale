#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0

"""Attach Intel Pin to an application and create per-thread FScale traces with VA-to-PA mappings."""

import argparse
import lzma
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time

PAGE_SIZE = 4096
PRESENT = 1 << 63
PFN_MASK = (1 << 55) - 1
NO_MAPPING = 0x0FFFFFFF
PAGE_ENTRY = struct.Struct("<Q")
MAPPING = struct.Struct("<QQ")
TRACE_RECORD_SIZE = 72
TRACE_MEMORY = struct.Struct("<7Q")
PHYSICAL_OFFSET = 64


def snapshot(pid):
    """Write the process's present VA-to-PA page mappings to stdout."""
    if os.sysconf("SC_PAGE_SIZE") != PAGE_SIZE:
        raise ValueError("FScale trace capture requires 4 KiB base pages")
    proc = Path("/proc") / str(pid)
    with (proc / "maps").open() as maps, (proc / "pagemap").open("rb", buffering=0) as pagemap:
        for line in maps:
            start, end = (int(address, 16) for address in line.split()[0].split("-"))
            if start >= 1 << 63:  # Skip the kernel's vsyscall mapping on x86-64.
                continue
            for va in range(start, end, PAGE_SIZE * 4096):
                size = min(4096, (end - va) // PAGE_SIZE) * PAGE_ENTRY.size
                entries = os.pread(pagemap.fileno(), size, (va // PAGE_SIZE) * PAGE_ENTRY.size)
                for index, (value,) in enumerate(PAGE_ENTRY.iter_unpack(entries)):
                    pfn = value & PFN_MASK
                    if value & PRESENT and pfn:
                        sys.stdout.buffer.write(MAPPING.pack(va + index * PAGE_SIZE, pfn * PAGE_SIZE))


def update_mappings(pid, work_dir, mappings):
    snapshot_file = work_dir / "snapshot.bin"
    with snapshot_file.open("wb") as output:
        status = subprocess.run(
            ["sudo", "-n", sys.executable, str(Path(__file__).resolve()), "--snapshot", str(pid)],
            stdout=output,
        )
    if status.returncode:
        return False
    with snapshot_file.open("rb") as data:
        for block in iter(lambda: data.read(MAPPING.size * 4096), b""):
            mappings.update(MAPPING.iter_unpack(block))
    return True


def translate(raw, target, mappings):
    total = raw.stat().st_size
    if not total or total % TRACE_RECORD_SIZE:
        raise ValueError("Pin did not write a complete FScale trace")
    translated = memory_records = 0
    with raw.open("rb") as source, lzma.open(target, "xb") as output:
        record = bytearray(TRACE_RECORD_SIZE)
        while source.readinto(record):
            dest0, dest1, src0, src1, src2, src3, physical = TRACE_MEMORY.unpack_from(record, 16)
            addresses = (src0, src1, src2, src3, dest0, dest1)
            if any(addresses):
                memory_records += 1
                if physical == NO_MAPPING:
                    for address in addresses:
                        offset = address % PAGE_SIZE
                        if address and (page := mappings.get(address - offset)) is not None:
                            PAGE_ENTRY.pack_into(record, PHYSICAL_OFFSET, page + offset)
                            translated += 1
                            break
            output.write(record)
    return total // TRACE_RECORD_SIZE, memory_records, translated


def publish_traces(args, work_dir, mappings):
    raw_files = sorted(
        (path for path in work_dir.glob("input_thread_*.trace") if path.stat().st_size),
        key=lambda path: tuple(map(int, path.stem.split("_")[2:])),
    )
    if not raw_files:
        raise RuntimeError("Pin did not record any threads")
    if args.thread is not None and len(raw_files) != 1:
        raise RuntimeError("Pin recorded more than one trace for the selected thread ID")
    prefix = args.output.name
    if prefix.endswith(".trace.xz"):
        prefix = prefix[:-len(".trace.xz")]

    staged = []
    for raw in raw_files:
        thread = raw.stem[len("input_"):]
        target = args.output if args.thread is not None else args.output.with_name(f"{prefix}_{thread}.trace.xz")
        if os.path.lexists(target):
            raise FileExistsError(target)
        staged.append((raw, work_dir / (raw.stem + ".trace.xz"), target))

    results = []
    for raw, temporary, target in staged:
        results.append((target, *translate(raw, temporary, mappings)))
        raw.unlink()

    published = []
    try:
        for _, temporary, target in staged:
            os.link(temporary, target)
            published.append(target)
    except OSError:
        for target in published:
            target.unlink()
        raise
    return results


def capture(args):
    pin = args.pin_root.resolve() / "pin"
    tool = Path(__file__).resolve().parent / "obj-intel64" / "fscale_trace.so"
    if not os.access(pin, os.X_OK) or not tool.is_file():
        raise ValueError("Set PIN_ROOT to the Intel Pin toolkit and build the Pintool first")
    if args.thread is not None and os.path.lexists(args.output):
        raise FileExistsError(args.output)
    if not args.output.parent.is_dir():
        raise ValueError(f"Output directory does not exist: {args.output.parent}")
    subprocess.run(["sudo", "-v"], check=True)
    with tempfile.TemporaryDirectory(prefix=".fscale-trace-", dir=args.output.parent.resolve()) as directory:
        work_dir = Path(directory)
        marker = work_dir / "input.done"
        mappings = {}
        if not update_mappings(args.pid, work_dir, mappings):
            raise RuntimeError(f"Could not read pagemap for PID {args.pid}")
        if not mappings:
            raise RuntimeError("No physical page frames are visible; run on a host with CAP_SYS_ADMIN")

        command = [
            "sudo", "-n", str(pin), "-logfile", str(work_dir / "pin.log"),
            "-pid", str(args.pid), "-t", str(tool),
            "-o", str(work_dir / "input"), "-s", str(args.skip), "-t", str(args.instructions),
        ]
        if args.thread is not None:
            command.extend(("-thread", str(args.thread)))
        deadline = time.monotonic() + args.timeout
        subprocess.run(command, check=True, timeout=args.timeout)
        next_snapshot = time.monotonic() + args.snapshot_interval
        proc = Path("/proc") / str(args.pid)
        while not marker.is_file():
            now = time.monotonic()
            if not proc.exists() and not marker.is_file():
                raise RuntimeError("The application exited before Pin finalized the trace")
            if now >= deadline:
                raise TimeoutError("Pin did not finalize the trace before the capture timeout")
            if now >= next_snapshot:
                if not update_mappings(args.pid, work_dir, mappings) and proc.exists():
                    raise RuntimeError(f"Could not read pagemap for PID {args.pid}")
                next_snapshot = time.monotonic() + args.snapshot_interval
            time.sleep(0.05)
        status = marker.read_text().strip()
        if status == "empty":
            raise RuntimeError("No instructions were recorded; check the thread selection and skip count")
        if status != "ok":
            raise RuntimeError("Pin could not finalize the thread traces")
        if proc.exists():
            update_mappings(args.pid, work_dir, mappings)
        return publish_traces(args, work_dir, mappings)


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--snapshot":
        snapshot(int(sys.argv[2]))
        return
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pid", type=int, help="PID of the running application")
    parser.add_argument("output", type=Path, help="output prefix, or a .trace.xz file for --thread")
    parser.add_argument("--pin-root", type=Path, default=os.environ.get("PIN_ROOT"))
    parser.add_argument("--instructions", type=int, default=20000, help="total instruction limit across captured threads")
    parser.add_argument("--thread", type=int, help="record only this Pin thread ID (default: all threads)")
    parser.add_argument("--skip", type=int, default=0, help="total instructions to skip after attach")
    parser.add_argument("--snapshot-interval", type=float, default=1.0, help="seconds between pagemap samples")
    parser.add_argument("--timeout", type=float, default=300.0, help="maximum seconds to wait for Pin")
    args = parser.parse_args()
    if args.pin_root is None:
        parser.error("Set PIN_ROOT or pass --pin-root")
    if args.pid <= 0 or args.instructions <= 0 or args.skip < 0:
        parser.error("PID and instruction count must be positive; skip must be nonnegative")
    if args.thread is not None and not 0 <= args.thread <= 0x7FFFFFFF:
        parser.error("Thread ID must be a nonnegative signed 32-bit integer")
    if not all(math.isfinite(value) and value > 0 for value in (args.snapshot_interval, args.timeout)):
        parser.error("Snapshot interval and timeout must be finite and positive")
    try:
        results = capture(args)
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as err:
        parser.exit(1, f"FScale capture: {err}\n")
    for path, records, memory, translated in results:
        print(f"Wrote {records:,} instructions to {path} ({translated:,}/{memory:,} memory records mapped)")


if __name__ == "__main__":
    main()
