#!/usr/bin/env python3
"""
HealthTracker Python API executable builder using PyInstaller.

Builds the Python backend as a single-file executable and stages it at
``embedded/HealthTrackerAPI`` (``.exe`` on Windows). CMake embeds that file
into the Qt ``HealthTracker`` executable as a resource, so the finished
build is one application executable with no separate API executable to
ship or copy next to the UI.

The staging directory ``build-api/`` is used for all PyInstaller
intermediates and is removed afterwards; the CMake ``build/`` directory
is never touched.
"""

import argparse
import platform
import shutil
import subprocess
import sys
from pathlib import Path


def run_command(cmd, cwd=None):
    """Run a command, raising on failure."""
    print(f"Running: {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"ERROR: Command failed with exit code {result.returncode}")
        print(f"stdout: {result.stdout}")
        print(f"stderr: {result.stderr}")
        raise subprocess.CalledProcessError(result.returncode, cmd)
    return result


def build_pyinstaller(project_dir: Path, output_dir: Path):
    """Build the Python API executable and stage it in ``output_dir``."""
    system = platform.system().lower()
    exe_name = "HealthTrackerAPI.exe" if system == "windows" else "HealthTrackerAPI"

    staging = project_dir / "build-api"
    dist_dir = staging / "dist"

    cmd = [
        sys.executable, "-m", "PyInstaller",
        "--noconfirm",
        "--clean",
        "--onefile",
        "--console",
        "--name=HealthTrackerAPI",
        "--paths", ".",
        "--specpath", str(staging),
        "--workpath", str(staging / "work"),
        "--distpath", str(dist_dir),
        "backend/health_api.py",
    ]
    if system == "linux":
        cmd.extend(["--strip"])

    print(f"Building {exe_name} for {system}...")
    try:
        run_command(cmd, cwd=project_dir)
        built = dist_dir / exe_name
        if not built.exists():
            raise FileNotFoundError(f"PyInstaller did not produce {built}")
        output_dir.mkdir(parents=True, exist_ok=True)
        target = output_dir / exe_name
        shutil.copy2(built, target)
        print(f"Staged {target} ({target.stat().st_size} bytes)")
    finally:
        if staging.exists():
            shutil.rmtree(staging, ignore_errors=True)

    print("Build complete: the API executable is embedded by CMake into HealthTracker.")


def main():
    project_dir = Path(__file__).parent.absolute()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=project_dir / "embedded",
        help="Where to stage the API executable for embedding (default: embedded/)",
    )
    args = parser.parse_args()

    print(f"Project directory: {project_dir}")

    try:
        import PyInstaller  # noqa: F401
    except ImportError:
        print("PyInstaller not found. Installing...")
        subprocess.run([sys.executable, "-m", "pip", "install", "pyinstaller"], check=True)

    build_pyinstaller(project_dir, args.output_dir)

    print("\nDone! Rebuild the UI to embed it, e.g. on Windows:")
    print("  .\\build.ps1 -SingleExe")


if __name__ == "__main__":
    main()
