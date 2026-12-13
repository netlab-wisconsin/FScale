# FScale

Artifact for *Understanding and Optimizing Scalability of Coherent CXL Memory Fabric*, NSDI 2027. This repository contains the FScale simulator, build configurations, and a tool for capturing application traces with virtual-to-physical address mappings.

## 1. Trace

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

python3 tracing/capture.py "$APP_PID" my-app --instructions 2000000000
```

Pin attaches once and writes a separate trace for each thread that contributes instructions, such as `my-app_thread_0.trace.xz` and `my-app_thread_1.trace.xz`. Configure the number of threads when starting your application. For OpenMP applications, `OMP_NUM_THREADS=8` requests eight threads. As in the original experiment tracer, the instruction limit and `--skip` apply to the total across recorded threads.

Use `--thread` to capture a single Pin thread ID and supply the full output filename, for example `my-app.trace.xz --thread 0`. Use `--snapshot-interval` to change the default one-second sampling interval and `--timeout` to extend the wait for Pin. Pin stays loaded until the application exits. Run a new application instance to capture again. For hosts that restrict attaching, see the [Intel Pin user guide](https://software.intel.com/sites/landingpage/pintool/docs/98869/Pin/doc/html/index.html#RESTRICTIONS).

### Virtual-to-physical address mapping

The helper samples `/proc/<pid>/pagemap` before attaching, at intervals during capture, and once more if the process is still running. It joins the latest observed mapping for each virtual page with the instruction stream recorded by Pin. Each [72-byte FScale record](simulator/inc/trace_instruction.h) has one physical-address field. The helper uses the first operand with a sampled mapping, checking source operands before destination operands. It reports the mapped fraction of memory instructions when it writes the compressed file. Instructions without a sampled mapping retain the unmapped value.

### Example BFS trace

The included [BFS traces](examples/bfs-g29/) contain 200,000 instructions across eight threads of the [GAP Benchmark Suite](https://github.com/sbeamer/gapbs) running `OMP_NUM_THREADS=8 ./bfs -g 29`. The [six-core run example](#run-the-simulator) uses threads 0 through 5.

## 2. Build the simulator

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

| Build mode | Default simulated cores | Features |
| --- | --- | --- |
| `baseline-occupancy-warmup` | 6 | Directory baseline with occupancy-based warmup |
| `baseline-instruction-warmup` | 6 | Directory baseline with instruction-count warmup |
| `FScale_with_EB` | 6 | Eviction Buffer |
| `FScale_with_RED` | 6 | Directory Redirection |
| `FScale_with_EB_RED` | 6 | Eviction Buffer and Directory Redirection |
| `FScale_with_EB_RED_SC` | 6 | Eviction Buffer, Directory Redirection, and Switch Cache |
| `switch-cache-off`, `switch-cache-on` | 4, 8, 16, 32, 64 | Switch Cache scaling with the cache disabled or enabled |
| `host-orchestration-baseline`, `cms-pifo` | 16 | Host orchestration with CMS+PIFO disabled or enabled |

Build the six-core directory baseline to run the bundled BFS example.

```bash
python3 build.py --mode baseline-instruction-warmup --cores 6 \
  --vcpkg-triplet-dir "$VCPKG_TRIPLET_DIR"
```

Each build directory under `build/` contains the simulator binary, effective JSON configuration, and compiler command log. Use `--build-root` to change the output directory.

## 3. Fscale Scalability

Use the `directory-scaling` profile for the experiments that start with a logically full directory. Each directory accounts for virtual entries until requests replace them or the selected mechanism evicts them. This profile supports 4, 8, 16, 32, and 64 simulated cores, corresponding to 2, 4, 8, 16, and 32 hosts.

Select `baseline-full-directory`, `FScale_with_EB`, `FScale_with_RED`, `FScale_with_EB_RED`, or `FScale_with_EB_RED_SC`. For example, build the two-host configuration with Eviction Buffer, Directory Redirection, and Switch Cache enabled.

```bash
python3 build.py --profile directory-scaling --mode FScale_with_EB_RED_SC --cores 4 \
  --vcpkg-triplet-dir "$VCPKG_TRIPLET_DIR"
```

Set `CHAMPSIM` to the executable path printed by that build and point `TRACE_DIR` to your traces. Run with `-w 0` to start measuring immediately from the logically full directory state.

```bash
"$CHAMPSIM" "$TRACE_DIR/core-0.trace.xz" "$TRACE_DIR/core-1.trace.xz" \
  "$TRACE_DIR/core-2.trace.xz" "$TRACE_DIR/core-3.trace.xz" -w 0 -i 50000
```

The scalability analysis uses aggregate IPC at instruction checkpoints selected after the runs. It normalizes each workload to its own two-host baseline and takes the arithmetic mean across 24 workloads.

## 4. Run the simulator

Set `CHAMPSIM` to the executable path printed by the six-core build. Supply one `.trace.xz` file per simulated core, in core order.

```bash
CHAMPSIM=/path/to/build-output/bin/champsim
TRACE_DIR="$PWD/examples/bfs-g29"
"$CHAMPSIM" "$TRACE_DIR/bfs_thread_0.trace.xz" "$TRACE_DIR/bfs_thread_1.trace.xz" \
  "$TRACE_DIR/bfs_thread_2.trace.xz" "$TRACE_DIR/bfs_thread_3.trace.xz" \
  "$TRACE_DIR/bfs_thread_4.trace.xz" "$TRACE_DIR/bfs_thread_5.trace.xz" -w 0 -i 50000
```

The smoke test uses a 50,000-instruction limit and prints region-of-interest statistics. The bundled files have different lengths, so ChampSim may restart a trace during the test. In instruction mode, `Reached end of trace` marks a restart. To avoid repeating a trace, capture more instructions than the combined warmup and simulation limits.

## 5. Reproduce

### Prerequisites

- A Linux x86-64 machine with Docker.
- At least 100 GB of free disk space for the Docker image, plus additional space for unpacking and simulation outputs.
- On Ubuntu, install and start Docker if it is missing.

  ```bash
  sudo apt-get update && sudo apt-get install -y docker.io && sudo systemctl start docker
  ```

  Omit `sudo` from the Docker commands below if your account already has direct access to Docker.

- Disable any external watchdog that would stop this evaluation or its simulator processes. If you launch the evaluation with GNU `timeout`, use `0s` to disable that timeout.

  ```bash
  mkdir -p fscale-output && timeout 0s sudo docker run --name fscale-eval --network none --user "$(id -u):$(id -g)" --mount "type=bind,src=$PWD/fscale-output,dst=/output" ghcr.io/hi-minjae/fscale-artifact-public:reproduce
  ```

  If a cluster scheduler manages the evaluation, configure its wall-time limit separately.

Allow roughly 10 days for the full evaluation on an AMD Threadripper workstation. This is an estimate and depends on the CPU model and available cores.

### 5-1 Smoke test

```bash
mkdir -p fscale-smoke && sudo docker run --rm --network none --user "$(id -u):$(id -g)" --mount "type=bind,src=$PWD/fscale-smoke,dst=/output" ghcr.io/hi-minjae/fscale-artifact-public:reproduce --smoke
```

The smoke test saves PNGs rendered from archived data under `fscale-smoke/run-*/figures/` and a side-by-side comparison with the paper figures as `comparison_preview.png` in the run directory.

### 5-2 Full evaluation

Start the full evaluation.

```bash
mkdir -p fscale-output && sudo docker run -d --name fscale-eval --network none --user "$(id -u):$(id -g)" --mount "type=bind,src=$PWD/fscale-output,dst=/output" ghcr.io/hi-minjae/fscale-artifact-public:reproduce
```

To check progress, enter the new `fscale-output/run-*/` directory and run `cat launch.log`. The log reports job completion in 5% increments.

## Licenses

ChampSim and the FScale tracing sources use the [Apache License 2.0](simulator/LICENSE). Included third-party headers retain their accompanying notices.
