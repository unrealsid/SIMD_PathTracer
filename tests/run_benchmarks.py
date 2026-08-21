import subprocess
import statistics
import time
import matplotlib.pyplot as plt
import sys
import os

# Both binaries are MSVC Release builds (/O2 /Ob2 /DNDEBUG).
#
# SIMD_EXE   - this project's console target. The viewer is a windowed app and cannot report
#              timings to stdout, so benchmarking always goes through the console one.
# BOOK_EXE   - "Ray Tracing in One Weekend", InOneWeekend target, built from the book repo.
#
# Both render the same five sphere development scene at the same samples_per_pixel and max
# depth, so the only difference being measured is a 4-wide SSE packet tracer against the
# book's scalar double precision one.
SIMD_EXE = r"C:\Users\Sid\Documents\Visual_Studio_18\Code\PathTracing\cmake-build-release-visual-studio\Release\PathTracing.exe"
BOOK_EXE = r"C:\Users\Sid\Documents\Visual_Studio_18\Code\raytracing.github.io\build\Release\inOneWeekend.exe"

# Both programs print exactly one number to stdout: the milliseconds spent inside the render
# loop. Setup and file output sit outside that timer on both sides, so nothing here measures
# disk. The arguments below are what keep it that way.
#
#   SIMD:  <width> time    -> "time" suppresses the P3 image, leaving only the number
#   book:  <width> none    -> "none" skips the PPM write entirely
#
# Never let either write to a pipe Python then reads as text, and never redirect to NUL on
# Windows: NUL reports as a character device, the CRT drops full buffering, and the process
# spends longer in syscalls than in the renderer.
SIMD_ARGS = ["time"]
BOOK_ARGS = ["none"]

# Timing protocol. The first run of any process pays for image load, cold page cache and CPU
# clock ramp, and comes out 2-3x slow, so it is discarded.
WARMUP_RUNS = 1
TIMED_RUNS = 5
SETTLE_SECONDS = 1.0

# Clean square sweep - the baseline curve.
# Trim this if a full pass takes too long. The estimate printed at startup is the guide; the
# top few sizes dominate, so dropping 4096 alone roughly halves the total.
SQUARE_DIMS = list(range(256, 4096 + 1, 256))

# Real display panels. NOTE: both renderers derive height from a hardcoded 16:9 aspect ratio
# and ignore any height passed on the command line, so only the WIDTH of each entry changes
# what gets rendered. The heights below are the real panel heights, kept for labelling only;
# rendered_height() gives what actually runs. Entries must have distinct widths or they are
# duplicate measurements.
ASPECT_RATIO = 16.0 / 9.0

SCREEN_RESOLUTIONS = [
    ("FWVGA",      854,  480),
    ("iPhone 15", 1179, 2556),
    ("720p",      1280,  720),
    ("WXGA",      1366,  768),
    ("WXGA+",     1440,  900),
    ("HD+",       1600,  900),
    ("1080p",     1920, 1080),
    ("QHD",       2560, 1440),
    ("Retina 15", 2880, 1800),
    ("UWQHD",     3440, 1440),
    ("4K UHD",    3840, 2160),
]

# Rough per-pixel costs, measured at 1366x768 on the development scene. Only used for the
# startup runtime estimate, so being a little stale is harmless.
SIMD_US_PER_PIXEL = 1.2
BOOK_US_PER_PIXEL = 2.9

ANNOTATE_SQUARES = False  # per-point ms labels get unreadable past ~8 points


def rendered_height(width):
    """What both renderers actually produce, mirroring Camera4::initialize()."""
    return max(int(width / ASPECT_RATIO), 1)


def run_once(executable, extra_args, width):
    """One process launch. Returns the render time in ms the binary reports on stdout."""
    command = [executable, str(width)] + extra_args
    res = subprocess.run(command, capture_output=True, text=True)

    if res.returncode != 0:
        print(f"Error running {os.path.basename(executable)} at width {width}: {res.stderr}")
        sys.exit(1)

    try:
        return float(res.stdout.strip())
    except ValueError:
        print(f"Error: {os.path.basename(executable)} did not print a time at width {width}.")
        print(f"  stdout: {res.stdout[:200]!r}")
        sys.exit(1)


def measure(executable, extra_args, width):
    """Discard the warm-up runs, then average TIMED_RUNS. Returns (mean, stdev)."""
    for _ in range(WARMUP_RUNS):
        run_once(executable, extra_args, width)

    # Let clocks and the scheduler settle before the runs that count
    time.sleep(SETTLE_SECONDS)

    samples = [run_once(executable, extra_args, width) for _ in range(TIMED_RUNS)]

    spread = statistics.stdev(samples) if len(samples) > 1 else 0.0

    return statistics.mean(samples), spread


def estimate_runtime(cases):
    """Wall clock guess in seconds, so a long sweep can be cancelled before it starts."""
    runs = WARMUP_RUNS + TIMED_RUNS
    seconds = 0.0

    for _label, w, _h in cases:
        pixels = w * rendered_height(w)
        seconds += runs * pixels * (SIMD_US_PER_PIXEL + BOOK_US_PER_PIXEL) / 1e6
        seconds += 2 * SETTLE_SECONDS

    return seconds


def benchmark(cases, title):
    """cases: list of (label, width, height). Returns a list of result dicts."""
    print(f"\n{title}")
    print(f"{'Case':<11} | {'Rendered':<11} | {'MPix':>6} | "
          f"{'SIMD (ms)':>16} | {'One Weekend (ms)':>16} | {'Speedup':>7}")
    print("-" * 89)

    rows = []
    for label, w, h in cases:
        v_time, v_spread = measure(SIMD_EXE, SIMD_ARGS, w)
        s_time, s_spread = measure(BOOK_EXE, BOOK_ARGS, w)

        row = {
            "label": label,
            "width": w,
            "height": h,
            "rendered_height": rendered_height(w),
            "mpix": (w * rendered_height(w)) / 1e6,
            "vec": v_time,
            "vec_spread": v_spread,
            "scal": s_time,
            "scal_spread": s_spread,
            "speedup": s_time / v_time,
        }
        rows.append(row)

        rendered = f"{w}x{row['rendered_height']}"
        print(f"{label:<11} | {rendered:<11} | {row['mpix']:>6.2f} | "
              f"{v_time:>9.2f} +/-{v_spread:<5.2f} | "
              f"{s_time:>9.2f} +/-{s_spread:<5.2f} | {row['speedup']:>6.2f}x")

    return rows


def plot_results(square_rows, screen_rows):
    fig, ax_time = plt.subplots(figsize=(13, 8))

    # Pixel count is the x-axis rather than "N" so square and non-square renders are directly
    # comparable on the same scale.
    sq_x = [r["mpix"] for r in square_rows]

    ax_time.errorbar(sq_x, [r["scal"] for r in square_rows],
                     yerr=[r["scal_spread"] for r in square_rows],
                     label="One Weekend, scalar (square)", color="red",
                     marker="o", linewidth=2, capsize=3)
    ax_time.errorbar(sq_x, [r["vec"] for r in square_rows],
                     yerr=[r["vec_spread"] for r in square_rows],
                     label="Vectorized SIMD (square)", color="blue",
                     marker="s", linewidth=2, capsize=3)

    scr_x = [r["mpix"] for r in screen_rows]
    ax_time.scatter(scr_x, [r["scal"] for r in screen_rows],
                    label="One Weekend, scalar (display panel)", color="darkred",
                    marker="^", s=70, zorder=5, edgecolors="black", linewidths=0.5)
    ax_time.scatter(scr_x, [r["vec"] for r in screen_rows],
                    label="Vectorized SIMD (display panel)", color="darkblue",
                    marker="v", s=70, zorder=5, edgecolors="black", linewidths=0.5)

    # Ten of the panels sit below 2 megapixels, so stagger the labels across several rows or
    # they overlap into an unreadable clump.
    offsets = [-14, -25, -36, -47, -58]
    for i, r in enumerate(sorted(screen_rows, key=lambda x: x["mpix"])):
        ax_time.annotate(r["label"],
                         (r["mpix"], r["vec"]),
                         textcoords="offset points",
                         xytext=(0, offsets[i % len(offsets)]),
                         ha="center",
                         fontsize=8,
                         color="darkblue",
                         fontweight="bold")

    if ANNOTATE_SQUARES:
        for r in square_rows:
            ax_time.annotate(f"{r['scal']:.0f}ms", (r["mpix"], r["scal"]),
                             textcoords="offset points", xytext=(0, 10),
                             ha="center", fontsize=8, color="darkred", fontweight="bold")
            ax_time.annotate(f"{r['vec']:.0f}ms", (r["mpix"], r["vec"]),
                             textcoords="offset points", xytext=(0, -15),
                             ha="center", fontsize=8, color="darkblue", fontweight="bold")

    ax_time.set_title(f"SIMD packet tracer vs Ray Tracing in One Weekend\n"
                      f"MSVC Release, development scene, render time only "
                      f"(mean of {TIMED_RUNS} runs)",
                      fontsize=14, fontweight="bold")
    ax_time.set_xlabel("Pixel count (megapixels)", fontsize=12)
    ax_time.set_ylabel("Render time (milliseconds)", fontsize=12)
    ax_time.grid(True, linestyle="--", alpha=0.7)
    ax_time.legend(fontsize=10)

    plt.tight_layout()
    plt.savefig("benchmark_results.png", dpi=300)
    print("\n[SUCCESS] Graph saved as 'benchmark_results.png'.")
    plt.show()


def run_benchmark_and_graph():
    print("=====================================================")
    print(" PHASE 1: BENCHMARKING & GRAPHING")
    print("=====================================================")
    print(f" {WARMUP_RUNS} warm-up + {TIMED_RUNS} timed runs per measurement,"
          f" {SETTLE_SECONDS}s settle")

    square_cases = [(f"{d}^2", d, d) for d in SQUARE_DIMS]

    estimate = estimate_runtime(square_cases + SCREEN_RESOLUTIONS)
    print(f" Estimated wall clock: {estimate / 60:.0f} min"
          f"  (trim SQUARE_DIMS to shorten)")

    square_rows = benchmark(square_cases, "Square renders")
    screen_rows = benchmark(SCREEN_RESOLUTIONS, "Display resolutions")

    all_speedups = [r["speedup"] for r in square_rows + screen_rows]
    print(f"\nMean speedup across all cases: {statistics.mean(all_speedups):.2f}x")

    plot_results(square_rows, screen_rows)


def run_image_generation():
    print("\n=====================================================")
    print(" PHASE 2: IMAGE GENERATION (PPM)")
    print("=====================================================")

    cases = [(f"{d}^2", d, d) for d in SQUARE_DIMS] + SCREEN_RESOLUTIONS

    for _label, w, h in cases:
        vec_filename = f"image_simd_{w}x{rendered_height(w)}.ppm"
        book_filename = f"image_book_{w}x{rendered_height(w)}.ppm"

        print(f"Writing {vec_filename} and {book_filename}...")

        # The SIMD binary streams ASCII P3 on stdout when "time" is not passed, so it is
        # redirected straight into the file rather than routed through Python.
        with open(vec_filename, "w") as f_vec:
            subprocess.run([SIMD_EXE, str(w)], stdout=f_vec, text=True)

        # The book binary takes the output path directly and writes binary P6.
        subprocess.run([BOOK_EXE, str(w), book_filename], capture_output=True, text=True)

    print("\n[SUCCESS] All images successfully written to disk.")


if __name__ == "__main__":
    # Sanity check to ensure both binaries actually exist before we start
    missing = [path for path in (SIMD_EXE, BOOK_EXE) if not os.path.exists(path)]

    if missing:
        for path in missing:
            print(f"Error: Could not find executable at '{path}'.")
        print("Build both in MSVC Release first:")
        print("  cmake --build <build-dir> --config Release")
        sys.exit(1)

    run_benchmark_and_graph()
    #run_image_generation()
