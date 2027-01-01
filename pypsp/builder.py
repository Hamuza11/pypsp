from __future__ import annotations

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from .assets import prepare_assets
from .config import load_config


class BuildError(RuntimeError):
    pass


def framework_root() -> Path:
    """Return the directory containing native/, third_party/, and tools/.

    Editable/source installs use the repository layout.  Wheels carry the same
    layout below pypsp/_framework so an installed CLI can cross-compile too.
    """
    package_dir = Path(__file__).resolve().parent
    source_root = package_dir.parent
    if (source_root / "native" / "psp" / "Makefile").is_file():
        return source_root
    packaged_root = package_dir / "_framework"
    if (packaged_root / "native" / "psp" / "Makefile").is_file():
        return packaged_root
    raise BuildError("PyPSP framework resources are missing; reinstall pypsp")


def collect_sources(project_dir: Path, entry: str) -> list[dict[str, str]]:
    sources = []
    for path in sorted(project_dir.rglob("*.py")):
        relative = path.relative_to(project_dir)
        if relative.parts[0] in {"build", ".git", ".venv", "__pycache__"}:
            continue
        name = relative.as_posix()
        if name == "pypsp" or name.startswith("pypsp/"):
            raise BuildError("a project cannot provide its own top-level pypsp package")
        sources.append({"name": name, "path": str(path.resolve())})
    if not any(source["name"] == entry for source in sources):
        raise BuildError(f"entry point {entry} does not exist or is not a Python file")
    # Device modules belong to the Python package itself, not to the
    # native-resource directory (which is pypsp/_framework in a wheel).
    device_dir = Path(__file__).resolve().parent / "device" / "pypsp"
    for path in sorted(device_dir.rglob("*.py")):
        name = "pypsp/" + path.relative_to(device_dir).as_posix()
        if any(source["name"] == name for source in sources):
            raise BuildError(f"duplicate frozen module: {name}")
        sources.append({"name": name, "path": str(path.resolve())})
    return sources


def _run(command: list[str], cwd: Path, verbose: bool) -> str:
    result = subprocess.run(
        command,
        cwd=str(cwd),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        env={**os.environ, "PYTHONHASHSEED": "0"},
    )
    output = result.stdout or ""
    if verbose or result.returncode != 0:
        print(output, end="" if output.endswith("\n") else "\n")
    if result.returncode != 0:
        raise BuildError(f"command failed with exit code {result.returncode}: {' '.join(command)}")
    return output


def build_project(project_dir: Path, clean: bool = False, verbose: bool = False) -> dict:
    config = load_config(project_dir)
    project_dir = config["project_dir"]
    build_dir = project_dir / "build"
    if clean and build_dir.exists():
        shutil.rmtree(build_dir)
    build_dir.mkdir(parents=True, exist_ok=True)

    print(f"PyPSP: collecting {config['entry']} and project modules")
    sources = collect_sources(project_dir, config["entry"])
    print("PyPSP: converting assets")
    assets = prepare_assets(project_dir, build_dir)
    manifest = {"entry": config["entry"], "sources": sources, "assets": assets}
    manifest_path = build_dir / "freeze-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True), encoding="utf-8")
    content_path = build_dir / "app_content.c"
    _run(
        [sys.executable, str(framework_root() / "tools" / "freeze_sources.py"),
         str(manifest_path), str(content_path)],
        framework_root(), verbose,
    )

    jobs = str(os.cpu_count() or 2)
    command = [
        "make", "-C", str(framework_root() / "native" / "psp"),
        f"BUILD={build_dir.resolve()}", f"APP_CONTENT={content_path.resolve()}",
        f"PSP_EBOOT_TITLE={config['title']}", f"PSP_EBOOT_VERSION={config['version']}",
        f"PSP_FW_VERSION={config['firmware']}",
        f"PSP_LARGE_MEMORY={1 if config['large_memory'] else 0}", f"-j{jobs}",
    ]
    print(f"PyPSP: cross-compiling {len(sources)} Python modules and {len(assets)} assets")
    _run(command, framework_root(), verbose)
    eboot = build_dir / "EBOOT.PBP"
    if not eboot.is_file() or eboot.stat().st_size < 32:
        raise BuildError("the native build did not produce a valid build/EBOOT.PBP")
    with eboot.open("rb") as handle:
        if handle.read(4) != b"\x00PBP":
            raise BuildError("build/EBOOT.PBP has an invalid PBP header")
    print(f"PyPSP: created {eboot} ({eboot.stat().st_size} bytes)")
    return {"eboot": eboot, "config": config, "sources": sources, "assets": assets}
