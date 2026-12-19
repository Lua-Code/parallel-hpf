"""Run every demo picture through Sequential, OpenMP and MPI, then show the results.

    python demo/run_demo.py                          all pictures in data/input/demo
    python demo/run_demo.py my_photo.jpg             your own picture
    python demo/run_demo.py --threads 8 --processes 6
"""
import argparse
import hashlib
import html
import json
import re
import subprocess
import webbrowser
from pathlib import Path
from statistics import median

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "data" / "output" / "demo"
THRESHOLDS = [5, 10, 20, 40, 60, 90, 120, 180, 255]
COUNTS = [1, 2, 4, 6, 8]

parser = argparse.ArgumentParser(description="Parallel HPF demo")
parser.add_argument("images", nargs="*", type=Path,
                    help="pictures to use (default: data/input/demo)")
parser.add_argument("--exe", type=Path,
                    default=ROOT / "x64" / "Release" / "ParallelHPF.exe")
parser.add_argument("--threads", type=int, default=6)
parser.add_argument("--processes", type=int, default=4)
parser.add_argument("--repeats", type=int, default=5)
parser.add_argument("--no-open", action="store_true",
                    help="do not open the page in the browser")
args = parser.parse_args()

if not args.exe.is_file():
    parser.error(f"{args.exe} not found. Build Release | x64 first.")
if min(args.threads, args.processes, args.repeats) < 1:
    parser.error("threads, processes and repeats must be at least 1")

images = args.images or sorted(
    path for path in (ROOT / "data" / "input" / "demo").iterdir()
    if path.suffix.lower() in (".jpg", ".jpeg", ".png", ".bmp")
)
for path in images:
    if not path.is_file():
        parser.error(f"Picture not found: {path}")


def pixel_count(path):
    with Image.open(path) as picture:
        return picture.width * picture.height


# Smallest first, so the effect of image size on speedup is easy to see.
images = sorted(images, key=pixel_count)

OUTPUT.mkdir(parents=True, exist_ok=True)


def run(mode, count, image, edges, threshold, *extra):
    """Run the program once and return its total time in milliseconds."""
    command = [str(args.exe.resolve()), "--mode", mode,
               "--input", str(image), "--output", str(edges),
               "--threshold", str(threshold), *map(str, extra)]
    if mode == "openmp":
        command += ["--threads", str(count)]
    elif mode == "mpi":
        command = ["mpiexec", "-n", str(count)] + command

    result = subprocess.run(command, capture_output=True, text=True, timeout=180)
    timing = re.search(r"total_ms=(\S+)", result.stdout)
    if result.returncode != 0 or timing is None:
        raise SystemExit(f"{mode} failed on {image.name}:\n{result.stderr}")
    return float(timing.group(1))


def timed(mode, count, image):
    """Median time of several runs, with one warm-up run first."""
    scratch = OUTPUT / "timing.png"
    run(mode, count, image, scratch, 60)
    return median(run(mode, count, image, scratch, 60)
                  for _ in range(args.repeats))


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def process(number, image):
    with Image.open(image) as picture:
        picture.convert("RGB").save(OUTPUT / f"{number}_original.png")
        width, height = picture.size
    print(f"\n{image.name}  ({width} x {height})")

    # The signed filter values and every edge map must match in all modes.
    matches = True
    for threshold in THRESHOLDS:
        digests = set()
        for mode, count in [("sequential", 1), ("openmp", args.threads),
                            ("mpi", args.processes)]:
            edges = OUTPUT / (f"{number}_t{threshold}.png"
                              if mode == "sequential" else f"check_{mode}.png")
            raw = OUTPUT / f"check_{mode}.bin"
            extra = ["--hpf-output", raw]
            if mode == "sequential":
                extra += ["--hpf-image", OUTPUT / f"{number}_hpf.png"]
            run(mode, count, image, edges, threshold, *extra)
            digests.add((digest(edges), digest(raw)))
        matches = matches and len(digests) == 1
    print("  All three modes identical:", "YES" if matches else "NO")

    rows = []
    for label, mode, count in [
        ("Sequential", "sequential", 1),
        (f"OpenMP, {args.threads} threads", "openmp", args.threads),
        (f"MPI, {args.processes} processes", "mpi", args.processes),
    ]:
        milliseconds = timed(mode, count, image)
        speedup = rows[0]["ms"] / milliseconds if rows else 1.0
        rows.append({"label": label, "ms": milliseconds, "speedup": speedup})
        print(f"  {label:20} {milliseconds:8.2f} ms   {speedup:5.2f}x")

    return {"id": number, "name": image.name, "width": width, "height": height,
            "matches": matches, "rows": rows}


def scaling(image, baseline):
    print(f"\nChanging the thread and process count on {image.name}")
    rows = []
    for count in COUNTS:
        openmp = baseline / timed("openmp", count, image)
        mpi = baseline / timed("mpi", count, image)
        rows.append((count, openmp, mpi))
        print(f"  {count}:  OpenMP {openmp:5.2f}x   MPI {mpi:5.2f}x")
    return rows


def timing_table(rows):
    body = "".join(
        f"<tr><td>{row['label']}</td><td>{row['ms']:.2f} ms</td>"
        f"<td>{row['speedup']:.2f}x</td></tr>" for row in rows)
    return ("<table><tr><th>Mode</th><th>Time</th><th>Speedup</th></tr>"
            f"{body}</table>")


def section(result):
    number = result["id"]
    start = THRESHOLDS.index(20)
    status = ("All three modes gave identical results" if result["matches"]
              else "The modes gave DIFFERENT results")
    return f"""
<section>
  <h2>{html.escape(result['name'])} <small>{result['width']} &times; {result['height']}</small></h2>
  <div class="pictures">
    <figure><img src="{number}_original.png" alt="Original picture"><figcaption>Original</figcaption></figure>
    <figure><img src="{number}_hpf.png" alt="High pass filter result"><figcaption>High pass filter</figcaption></figure>
    <figure><img id="edges{number}" src="{number}_t{THRESHOLDS[start]}.png" alt="Edge map">
      <figcaption><label>Edges, threshold <output id="value{number}">{THRESHOLDS[start]}</output>
      <input type="range" min="0" max="{len(THRESHOLDS) - 1}" value="{start}" data-id="{number}"></label></figcaption></figure>
  </div>
  <p class="{'ok' if result['matches'] else 'bad'}">{status}</p>
  {timing_table(result['rows'])}
</section>"""


results = [process(number, image) for number, image in enumerate(images, 1)]

scaling_rows = scaling(images[-1], results[-1]["rows"][0]["ms"])
scaling_body = "".join(
    f"<tr><td>{count}</td><td>{openmp:.2f}x</td><td>{mpi:.2f}x</td></tr>"
    for count, openmp, mpi in scaling_rows)

page = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>Parallel High Pass Filter</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body {{ font: 17px/1.5 "Segoe UI", sans-serif; color: #1b2430; background: #f5f6f8; margin: 0; }}
main {{ max-width: 1280px; margin: auto; padding: 24px; }}
h1 {{ margin: 0; }} h2 {{ margin: 0 0 12px; }} small {{ color: #5b6675; font-weight: normal; }}
section {{ background: white; border: 1px solid #d9dee5; border-radius: 8px; padding: 20px; margin-top: 24px; }}
.pictures {{ display: grid; grid-template-columns: repeat(3, 1fr); gap: 14px; }}
figure {{ margin: 0; }} img {{ width: 100%; display: block; cursor: zoom-in; }}
figcaption {{ padding-top: 6px; font-weight: 600; }} input {{ width: 100%; }}
table {{ border-collapse: collapse; min-width: 420px; }}
th, td {{ text-align: right; padding: 6px 14px; border-bottom: 1px solid #d9dee5; font-variant-numeric: tabular-nums; }}
th:first-child, td:first-child {{ text-align: left; }}
.ok {{ color: #17693a; font-weight: 600; }} .bad {{ color: #b3261e; font-weight: 700; }}
@media (max-width: 800px) {{ .pictures {{ grid-template-columns: 1fr; }} }}
</style></head><body><main>
<h1>Parallel High Pass Filter</h1>
<div>Team 28. Every picture and time below was produced by ParallelHPF.exe. Times are medians of {args.repeats} runs.</div>
{''.join(section(result) for result in results)}
<section><h2>More threads and processes <small>{html.escape(images[-1].name)}, speedup over Sequential</small></h2>
<table><tr><th>Count</th><th>OpenMP</th><th>MPI</th></tr>{scaling_body}</table></section>
</main><script>
const thresholds = {json.dumps(THRESHOLDS)};
for (const slider of document.querySelectorAll("input[type=range]")) {{
  const id = slider.dataset.id;
  thresholds.forEach(t => {{ new Image().src = `${{id}}_t${{t}}.png`; }});
  slider.addEventListener("input", () => {{
    const threshold = thresholds[slider.value];
    document.getElementById("edges" + id).src = `${{id}}_t${{threshold}}.png`;
    document.getElementById("value" + id).textContent = threshold;
  }});
}}
for (const picture of document.images) {{
  picture.addEventListener("click", () => window.open(picture.src));
}}
</script></body></html>"""

for leftover in [*OUTPUT.glob("check_*"), OUTPUT / "timing.png"]:
    leftover.unlink(missing_ok=True)

page_path = OUTPUT / "index.html"
page_path.write_text(page, encoding="utf-8")
print(f"\nDemo page: {page_path}")
if not args.no_open:
    webbrowser.open(page_path.as_uri())

raise SystemExit(0 if all(result["matches"] for result in results) else 1)
