from __future__ import annotations

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

from .assets import AssetError
from .builder import BuildError, build_project
from .config import ConfigError, load_config


MAIN_TEMPLATE = '''from pypsp import *

app = PSPApp("My First PSP Game")
screen = Screen()
pad = Controller()
player_x = 100

while app.running:
    app.clock.tick()
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    if pad.held(Button.RIGHT):
        player_x += 2
    if pad.held(Button.LEFT):
        player_x -= 2
    screen.fill_rect(player_x, 120, 24, 24, Color.CYAN)
    screen.text("Hello PSP!", 20, 20, Color.WHITE, 2)
    screen.text("D-pad moves; START quits", 20, 60, Color.YELLOW)
    screen.present()
'''

CONFIG_TEMPLATE = '''[project]
name = "{name}"
title = "{title}"
version = "01.00"
entry = "main.py"

[build]
firmware = "600"
large_memory = false
'''


def new_project(name: str, parent: Path | None = None) -> Path:
    if not name or name in {".", ".."}:
        raise ValueError("project name must not be empty")
    requested = Path(name)
    if requested.is_absolute() or len(requested.parts) > 1:
        destination = requested.resolve()
    else:
        destination = (parent or Path.cwd()) / requested
    project_name = destination.name
    if not project_name or project_name in {".", ".."}:
        raise ValueError("project name must include a directory name")
    if destination.exists() and (not destination.is_dir() or any(destination.iterdir())):
        raise ValueError(f"refusing to overwrite non-empty directory: {destination}")
    (destination / "assets").mkdir(parents=True, exist_ok=True)
    (destination / "main.py").write_text(MAIN_TEMPLATE, encoding="utf-8")
    (destination / "pypsp.toml").write_text(
        CONFIG_TEMPLATE.format(name=project_name, title=project_name.replace("_", " ").title()),
        encoding="utf-8",
    )
    (destination / "assets" / "README.txt").write_text(
        "Put PNG images and WAV audio here. They are embedded by pypsp build.\n",
        encoding="utf-8",
    )
    print(f"Created {destination}")
    print(f"Next: cd {destination} && pypsp build")
    return destination


def _project_argument(args: argparse.Namespace) -> Path:
    return Path(args.project).resolve() if args.project else Path.cwd().resolve()


def doctor() -> int:
    required = ["python3", "make", "psp-gcc", "psp-config", "psp-fixup-imports",
                "mksfoex", "pack-pbp", "psp-strip"]
    failed = False
    for tool in required:
        path = shutil.which(tool)
        print(f"{tool:12} {'OK ' + path if path else 'MISSING'}")
        failed = failed or path is None
    if shutil.which("psp-config"):
        result = subprocess.run(["psp-config", "--pspsdk-path"], capture_output=True, text=True)
        print(f"PSPSDK       {result.stdout.strip() if result.returncode == 0 else 'unavailable'}")
        failed = failed or result.returncode != 0
    for tool in ("ffmpeg", "PPSSPP", "ppsspp", "PPSSPPSDL"):
        print(f"optional {tool:5} {shutil.which(tool) or 'not found'}")
    return 1 if failed else 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="pypsp", description="Python development framework for PSP homebrew")
    parser.add_argument("--version", action="version", version="pypsp 0.1.0")
    subparsers = parser.add_subparsers(dest="command", required=True)
    new_parser = subparsers.add_parser("new", help="create a new PSP Python project")
    new_parser.add_argument("name")
    for command, help_text in (("build", "build an EBOOT.PBP"), ("clean", "remove build artifacts"),
                               ("package", "create a PSP/GAME deployable package"), ("run", "launch in PPSSPP")):
        command_parser = subparsers.add_parser(command, help=help_text)
        command_parser.add_argument("--project", help="project directory (default: current directory)")
        if command == "build":
            command_parser.add_argument("--clean", action="store_true")
            command_parser.add_argument("--verbose", action="store_true")
    subparsers.add_parser("doctor", help="check the local PSP toolchain")
    args = parser.parse_args(argv)
    try:
        if args.command == "new":
            new_project(args.name)
            return 0
        if args.command == "doctor":
            return doctor()
        project_dir = _project_argument(args)
        if args.command == "clean":
            build_dir = project_dir / "build"
            if build_dir.exists():
                shutil.rmtree(build_dir)
                print(f"Removed {build_dir}")
            return 0
        if args.command == "build":
            build_project(project_dir, clean=args.clean, verbose=args.verbose)
            return 0
        result = build_project(project_dir)
        if args.command == "package":
            config = result["config"]
            destination = project_dir / "build" / "PSP" / "GAME" / config["name"]
            destination.mkdir(parents=True, exist_ok=True)
            shutil.copy2(result["eboot"], destination / "EBOOT.PBP")
            print(f"PyPSP: packaged {destination / 'EBOOT.PBP'}")
            return 0
        if args.command == "run":
            emulator = os.environ.get("PYPSP_PPSSPP") or next(
                (shutil.which(tool) for tool in ("PPSSPP", "ppsspp", "PPSSPPSDL") if shutil.which(tool)),
                None,
            )
            if emulator is None:
                raise BuildError("PPSSPP was not found; set PYPSP_PPSSPP to its executable")
            subprocess.Popen([emulator, str(result["eboot"])])
            print(f"PyPSP: launched PPSSPP with {result['eboot']}")
            return 0
    except (BuildError, ConfigError, AssetError, ValueError, OSError) as exc:
        print(f"pypsp: error: {exc}", file=sys.stderr)
        return 1
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
