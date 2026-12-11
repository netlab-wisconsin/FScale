#!/usr/bin/env python3
"""Build a ChampSim configuration used in the FScale evaluation."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


SIMULATOR = Path(__file__).resolve().parent / "simulator"
HOST_ORCHESTRATION_FLAGS = (
    "-DSWITCH_BOTTLENECK_DEBUG",
    "-DSINGLE_TARGET_CPU=15",
)
DIRECTORY_MODES = {
    "baseline-occupancy-warmup": ("directory-baseline-98-6.json", "FSCALE_MODE_BASELINE_98"),
    "baseline-instruction-warmup": ("directory-6.json", "FSCALE_MODE_DIRECTORY_BASELINE"),
    "FScale_with_EB": ("directory-6.json", "FSCALE_MODE_EVICTION_BUFFER"),
    "FScale_with_RED": ("directory-6.json", "FSCALE_MODE_DIRECTORY_REDIRECTION"),
    "FScale_with_EB_RED": ("directory-6.json", "FSCALE_MODE_EVICTION_REDIRECTION"),
    "FScale_with_EB_RED_SC": ("directory-6.json", "FSCALE_MODE_EVICTION_REDIRECTION_SWITCH_CACHE"),
}
BUILDS = {
    (mode, 6): (config, ("-DFSCALE_DIRECTORY_EVALUATION", f"-D{macro}"), False)
    for mode, (config, macro) in DIRECTORY_MODES.items()
}
BUILDS.update({
    (f"switch-cache-{state}", cores): (
        f"switch-cache-{cores}.json",
        ("-DFSCALE_SWITCH_CACHE_EVALUATION", f"-DFSCALE_MODE_SWITCH_CACHE_{state.upper()}"),
        True,
    )
    for state in ("off", "on")
    for cores in (4, 8, 16, 32, 64)
})
BUILDS.update({
    ("host-orchestration-baseline", 16): (
        "host-orchestration-16.json",
        HOST_ORCHESTRATION_FLAGS,
        False,
    ),
    ("cms-pifo", 16): (
        "host-orchestration-16.json",
        HOST_ORCHESTRATION_FLAGS + (
            "-DCMS_PIFO",
            "-DCMS_CONTROL_INTERVAL=2500",
            "-DCMS_HOLD_TIME=300000",
            "-DCMS_BLOCK_REQUIRE_FULL_PRESSURE=0",
            "-DCMS_BLOCK_MIN_SCORE=1",
            "-DHOSTQ_CMS_SKIP_BLOCKED_BG=1",
        ),
        False,
    ),
})

DIRECTORY_SCALING_BUILDS = {
    ("baseline-full-directory" if mode == "baseline-occupancy-warmup" else mode, cores): (
        f"switch-cache-{cores}.json",
        ("-DFSCALE_DIRECTORY_EVALUATION", "-DFSCALE_DIRECTORY_SCALING", f"-D{macro}"),
        True,
    )
    for mode, (_, macro) in DIRECTORY_MODES.items()
    if mode != "baseline-instruction-warmup"
    for cores in (4, 8, 16, 32, 64)
}

MODE_ALIASES = {
    "directory-baseline-98": "baseline-occupancy-warmup",
    "directory-baseline": "baseline-instruction-warmup",
    "eviction-buffer": "FScale_with_EB",
    "directory-redirection": "FScale_with_RED",
    "eviction-redirection": "FScale_with_EB_RED",
    "eviction-redirection-switch-cache": "FScale_with_EB_RED_SC",
}


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = sorted({mode for mode, _ in (*BUILDS, *DIRECTORY_SCALING_BUILDS)})
    parser.add_argument("--mode", required=True, choices=[*modes, *MODE_ALIASES],
                        metavar="MODE", help="Build mode: " + ", ".join(modes))
    parser.add_argument("--cores", required=True, type=int)
    parser.add_argument("--profile", choices=("default", "directory-scaling"), default="default",
                        help="Use directory-scaling for the logically full directory setup in Figure 19")
    parser.add_argument("--vcpkg-triplet-dir", required=True, type=Path)
    parser.add_argument("--dramsim3-library", type=Path, help="Use an existing DRAMSim3 static archive")
    parser.add_argument("--build-root", default=Path("build"), type=Path)
    parser.add_argument("--compiler", default="g++", help="C++ compiler (default: g++)")
    parser.add_argument("--jobs", default=4, type=int)
    args = parser.parse_args()

    mode = MODE_ALIASES.get(args.mode, args.mode)
    builds = DIRECTORY_SCALING_BUILDS if args.profile == "directory-scaling" else BUILDS
    config = builds.get((mode, args.cores))
    if config is None:
        parser.error(f"{args.mode} does not have a {args.cores}-core configuration in the {args.profile} profile")
    if args.jobs < 1:
        parser.error("--jobs must be positive")

    triplet = args.vcpkg_triplet_dir.resolve()
    if not (triplet / "include").is_dir() or not (triplet / "lib").is_dir():
        parser.error("--vcpkg-triplet-dir must contain include/ and lib/")
    if args.dramsim3_library is not None and not args.dramsim3_library.is_file():
        parser.error("--dramsim3-library must point to a DRAMSim3 static archive")

    config_name, flags, full_static = config
    config_path = SIMULATOR / "configs" / config_name
    args.build_root.mkdir(parents=True, exist_ok=True)
    prefix = f"{args.mode}-{args.cores}-"
    if args.profile != "default":
        prefix = f"{args.profile}-{prefix}"
    output = Path(tempfile.mkdtemp(prefix=prefix, dir=args.build_root.resolve()))
    print(output, flush=True)
    shutil.copyfile(config_path, output / "config.json")

    if args.dramsim3_library is None:
        dramsim3_source = output / "DRAMsim3"
        shutil.copytree(SIMULATOR / "DRAMsim3", dramsim3_source)
        dramsim3 = dramsim3_source / "libdramsim3.a"
    else:
        dramsim3 = args.dramsim3_library.resolve()

    binary = output / "bin" / "champsim"
    environment = dict(os.environ, CXXFLAGS=" ".join(flags))
    compiler = subprocess.check_output([args.compiler, "--version"], text=True)
    manifest = {
        "mode": args.mode,
        "cores": args.cores,
        "profile": args.profile,
        "config": config_name,
        "config_sha256": sha256(config_path),
        "mode_flags": flags,
        "linkage": "static" if full_static else "dynamic",
        "compiler": compiler.splitlines()[0],
    }
    manifest_path = output / "build.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")

    with (output / "build.log").open("w") as log:
        if args.dramsim3_library is None:
            subprocess.run(
                ["make", f"-j{args.jobs}", f"CXX={args.compiler}", "libdramsim3.a"],
                cwd=dramsim3_source, stdout=log, stderr=subprocess.STDOUT, check=True,
            )
        subprocess.run(
            [
                sys.executable, str(SIMULATOR / "config.sh"),
                "--makefile", str(output / "_configuration.mk"), str(output / "config.json"),
            ],
            cwd=output, stdout=log, stderr=subprocess.STDOUT, check=True,
        )
        subprocess.run(
            [
                "make", "-f", str(SIMULATOR / "Makefile"), f"-j{args.jobs}",
                f"CXX={args.compiler}", "PORTABLE=0", f"FULL_STATIC={int(full_static)}", f"TRIPLET_DIR={triplet}",
                f"DRAMSIM3_LIBRARY={dramsim3}", str(binary),
            ],
            cwd=output, env=environment, stdout=log, stderr=subprocess.STDOUT, check=True,
        )

    manifest["dramsim3_sha256"] = sha256(dramsim3)
    manifest["binary_sha256"] = sha256(binary)
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
    print(binary)


if __name__ == "__main__":
    main()
