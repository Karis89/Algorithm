"""Build the C++17 baseline with relative paths, even in a Chinese Windows folder."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess


ROOT = Path(__file__).resolve().parents[1]
BIN = Path("build/basic/bin")
EXE = "JigsawSolver.exe" if os.name == "nt" else "JigsawSolver"


def needs_build():
    program = ROOT / BIN / EXE
    if not program.is_file():
        return True
    built = program.stat().st_mtime_ns
    return any(p.stat().st_mtime_ns > built for folder in ("src", "include")
               for p in (ROOT / folder).rglob("*") if p.suffix in {".h", ".cpp"})


def build(test=False):
    # An explicit CXX takes priority. The old C:\MinGW on this PC lacks std::filesystem.
    qt = Path("D:/Qt/Tools/mingw1310_64/bin/g++.exe")
    compiler = os.environ.get("CXX") or (str(qt) if qt.is_file() else shutil.which("g++"))
    if not compiler:
        raise SystemExit("请安装支持 C++17 的 g++，或将 CXX 设置为编译器的完整路径。")
    env = os.environ.copy()
    env["PATH"] = str(Path(compiler).parent) + os.pathsep + env["PATH"]
    flags = [compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Iinclude"]
    if os.name == "nt":
        flags.append("-static")
    (ROOT / BIN).mkdir(parents=True, exist_ok=True)
    core = ["src/core/puzzle.cpp", "src/core/cost_matrix.cpp"]
    modules = {"core": [], "matching": ["src/matching/matcher.cpp"],
               "baseline": ["src/baseline/baseline.cpp", "src/baseline/context.cpp"], "evaluation": ["src/evaluation/metrics.cpp"],
               "genetic": ["src/genetic/genetic_solver.cpp", "src/genetic/operators.cpp"],
               "rotation": sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "src/rotation").glob("*.cpp"))}
    sources = core + [s for group in modules.values() for s in group]
    sources += ["src/main.cpp", "src/experiment.cpp"]
    print("正在编译 C++17 拼图程序…", flush=True)
    subprocess.run([*flags, *sources, "-o", BIN / EXE], cwd=ROOT, env=env, check=True)
    if test:
        for name, files in modules.items():
            target = BIN / ("test_" + name + (".exe" if os.name == "nt" else ""))
            subprocess.run([*flags, *core, *files, f"tests/test_{name}.cpp", "-o", target],
                           cwd=ROOT, env=env, check=True)
            subprocess.run([ROOT / target], cwd=ROOT, check=True)
            print(name, "通过", flush=True)
        qt_cmake = Path("D:/Qt/Tools/CMake_64/bin/cmake.exe")
        cmake = shutil.which("cmake") or (str(qt_cmake) if qt_cmake.is_file() else None)
        if cmake:
            subprocess.run([cmake, f"-DPROGRAM={ROOT / BIN / EXE}", "-P", ROOT / "tests/smoke.cmake"],
                           cwd=ROOT / BIN.parent, check=True)
            print("smoke 通过")
        else:
            print("未找到 CMake，跳过命令行集成测试。")
    print("已生成", BIN / EXE)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="同时运行第一版的单元测试及可用的集成测试")
    build(parser.parse_args().test)
