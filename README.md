# FScale

ChampSim artifact for *Understanding and Optimizing Scalability of Coherent CXL Memory Fabric*, NSDI 2027. This repository contains the FScale simulator, build configurations, and a tool for capturing application traces with virtual-to-physical address mappings.

## Traces

### Capture an application trace with Intel Pin

Download and unpack [Intel Pin 3.31 for Linux](https://www.intel.com/content/www/us/en/developer/articles/tool/pin-a-binary-instrumentation-tool-downloads.html). Building the Pintool requires GNU Make and a C++17 GCC toolchain. The capture helper runs on x86-64 Linux with Python 3.8 or newer and 4 KiB base pages. It needs permission to attach Pin to the target process and `CAP_SYS_ADMIN` to read page frame numbers from [Linux pagemap](https://www.kernel.org/doc/html/latest/admin-guide/mm/pagemap.html). The capture helper uses `sudo` for the attach and pagemap reads.

```bash
export PIN_ROOT=/path/to/unpacked/pin
make -C tracing TARGET=intel64 obj-intel64/fscale_trace.so
```

Start the application and pass its PID to the capture helper. If the application is already running, use its existing PID.

```bash
./my_application &
APP_PID=$!

python3 tracing/capture.py "$APP_PID" my-app.trace.xz --instructions 20000
```

Pin records thread 0 by default. Use `--thread` for another Pin thread ID, `--skip` to skip instructions on that thread after attaching, and `--snapshot-interval` to change the default one-second sampling interval. The tracer stops recording at the instruction limit, and Pin stays loaded until the application exits. Run a new application instance to capture again. For hosts that restrict attaching, see the [Intel Pin user guide](https://software.intel.com/sites/landingpage/pintool/docs/98869/Pin/doc/html/index.html#RESTRICTIONS).

### Virtual-to-physical address mapping

The helper samples `/proc/<pid>/pagemap` before attaching, at intervals during capture, and once more if the process is still running. It joins the latest observed mapping for each virtual page with the instruction stream recorded by Pin. Each [72-byte FScale record](simulator/inc/trace_instruction.h) has one physical-address field. The helper uses the first operand with a sampled mapping, checking source operands before destination operands. It reports the mapped fraction of memory instructions when it writes the compressed file. Instructions without a sampled mapping retain the unmapped value.

### Example BFS trace

The included [BFS trace](examples/bfs-g29.trace.xz) contains 20,000 instructions captured shortly after starting the [GAP Benchmark Suite](https://github.com/sbeamer/gapbs) with `OMP_NUM_THREADS=1 ./bfs -g 29`. See [Run the simulator](#run-the-simulator) for a command using this trace.

## Build the simulator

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

The vcpkg triplet directory must contain `include/` and `lib/`. The build prints the path to its ChampSim executable. Use `--compiler` to select a GCC executable or `--jobs` to change the build parallelism. The switch-cache scaling configurations use static linking.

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

For example, build the four-core switch-cache baseline with this command.

```bash
python3 build.py --mode switch-cache-off --cores 4 \
  --vcpkg-triplet-dir "$VCPKG_TRIPLET_DIR"
```

Each build directory under `build/` contains the simulator binary, effective JSON configuration, and compiler command log. Use `--build-root` to change the output directory.

## Run the simulator

Set `CHAMPSIM` to the executable path printed by the build. Supply one `.trace.xz` file per simulated core, in core order. For a quick check of a four-core build, use the [included BFS trace](#example-bfs-trace) on all four cores.

```bash
CHAMPSIM=/path/to/build-output/bin/champsim
TRACE="$PWD/examples/bfs-g29.trace.xz"
"$CHAMPSIM" "$TRACE" "$TRACE" "$TRACE" "$TRACE" -w 0 -i 10000
```

The command uses a 10,000-instruction simulation limit and prints the region-of-interest statistics. To run your own workloads, replace the four trace arguments with the files assigned to the corresponding cores.

## Licenses

ChampSim and the FScale tracing sources use the [Apache License 2.0](simulator/LICENSE). Included third-party headers retain their accompanying notices.
