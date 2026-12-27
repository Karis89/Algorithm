"""Run from the project root. Only Python 3.9+ standard library is needed."""
import argparse
import csv
import json
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--config", type=Path, default=Path("experiments/configs/demo.json"))
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    exe = args.exe.resolve(strict=True)
    settings = json.loads(args.config.read_text(encoding="utf-8-sig"))
    jobs = settings["jobs"]
    if not jobs or not isinstance(jobs, list):
        parser.error("expected a nonempty jobs list")
    args.out.mkdir(parents=True, exist_ok=False)
    (args.out / "config.json").write_text(json.dumps(settings, indent=2), encoding="utf-8")
    failed = 0
    with (args.out / "summary.csv").open("w", newline="", encoding="utf-8") as summary, \
            (args.out / "status.csv").open("w", newline="", encoding="utf-8") as status:
        writer = None
        states = csv.writer(status)
        states.writerow(["run", "exit_code", "log"])
        index = 0
        for job in jobs:
            params = {**settings.get("common", {}), **job}
            seeds = params.pop("seeds", [42])
            if not isinstance(seeds, list) or not seeds:
                parser.error("seeds must be a nonempty list")
            if {"out", "seed"} & params.keys():
                parser.error("out and seed are managed by the runner; use seeds")
            for seed in seeds:
                index += 1
                name = f"run-{index:04}"
                folder = args.out / name
                log = args.out / (name + ".log")
                cmd = [str(exe), "--out", str(folder), "--seed", str(seed)]
                for key, value in params.items():
                    if key == "rotate":
                        if not isinstance(value, bool):
                            parser.error("rotate must be true or false")
                        if value:
                            cmd.append("--rotate")
                        continue
                    cmd.extend(["--" + key, str(value)])
                with log.open("wb") as stream:
                    result = subprocess.run(cmd, stdout=stream, stderr=subprocess.STDOUT)
                states.writerow([name, result.returncode, log.name])
                status.flush()
                solver = params.get("solver", "region-ga" if params.get("rotate") else "demo")
                print(f"{name} | solver={solver} | exit={result.returncode}")
                if result.returncode:
                    failed += 1
                    continue
                with (folder / "metrics.csv").open(newline="", encoding="utf-8") as fh:
                    row = next(csv.DictReader(fh))
                if writer is None:
                    fields = ["run", *row]
                    if any(j.get("rotate", settings.get("common", {}).get("rotate")) for j in jobs):
                        fields.extend(k for k in ("rotation_seed", "orientation_acc", "complete_acc",
                                                  "alignment_deg") if k not in fields)
                    writer = csv.DictWriter(summary, fieldnames=fields)
                    writer.writeheader()
                writer.writerow({"run": name, **row})
                summary.flush()
    if failed:
        raise SystemExit(f"{failed} run(s) failed. See status.csv and individual logs.")


if __name__ == "__main__":
    main()
