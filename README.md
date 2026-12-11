# FScale

ChampSim artifact for *Understanding and Optimizing Scalability of Coherent CXL Memory Fabric*, NSDI 2027. This repository contains the FScale simulator and its configurable ChampSim builds.

## Getting Started Instructions

Use x86-64 Linux, Python 3.8 or newer, and a C++17 GCC toolchain. The build also uses GNU Make and binutils. On Ubuntu, install the prerequisites with these commands.

```bash
sudo apt-get update
sudo apt-get install build-essential binutils git curl zip unzip tar \
  pkg-config autoconf automake libtool python3 xz-utils
```

Use a vcpkg checkout with Git history so it can resolve the dependency versions in the [vcpkg manifest](simulator/vcpkg.json).

```bash
export VCPKG_ROOT="$PWD/../vcpkg"
git clone --single-branch --branch 2023.10.19 https://github.com/microsoft/vcpkg.git "$VCPKG_ROOT"
"$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
(cd simulator && "$VCPKG_ROOT/vcpkg" install --triplet x64-linux)
export VCPKG_TRIPLET_DIR="$PWD/simulator/vcpkg_installed/x64-linux"
```

The vcpkg triplet directory must contain `include/` and `lib/`. A build compiles the bundled DRAMSim3 sources and prints the path to its ChampSim executable. Use `--compiler` to select a GCC executable or `--jobs` to change the build parallelism. The switch-cache scaling configurations use static linking.

| Build mode | Simulated cores |
| --- | --- |
| `directory-baseline-98` | 6 |
| `directory-baseline` | 6 |
| `eviction-buffer` | 6 |
| `directory-redirection` | 6 |
| `eviction-redirection` | 6 |
| `eviction-redirection-switch-cache` | 6 |
| `switch-cache-off`, `switch-cache-on` | 4, 8, 16, 32, 64 |
| `host-orchestration-baseline`, `cms-pifo` | 16 |

### Run ChampSim

Choose a build mode and the simulated core count. The build prints the path to the resulting executable.

```bash
python3 build.py --mode switch-cache-off --cores 4   --vcpkg-triplet-dir "$VCPKG_TRIPLET_DIR"
```

Set `CHAMPSIM` to the executable path and `TRACE_DIR` to a directory holding ChampSim input traces. Supply one trace per simulated core in core order.

```bash
"$CHAMPSIM" "$TRACE_DIR/core-0.trace.xz" "$TRACE_DIR/core-1.trace.xz"   "$TRACE_DIR/core-2.trace.xz" "$TRACE_DIR/core-3.trace.xz" -w 0 -i 10000
```

The FScale input record includes a physical-address field as defined in [trace_instruction.h](simulator/inc/trace_instruction.h).

## Detailed Instructions

Build outputs are stored under `build/`. Each output directory contains the executable, effective JSON configuration, and compiler command log. Set `--build-root` to use a different output directory.

ChampSim and DRAMSim3 retain their [Apache 2.0](simulator/LICENSE) and [DRAMSim3](simulator/DRAMsim3/LICENSE) license notices. Included third-party headers retain their accompanying notices.
