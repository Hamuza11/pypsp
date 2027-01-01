from __future__ import annotations

from pathlib import Path
import tomllib


class ConfigError(RuntimeError):
    pass


def load_config(project_dir: Path) -> dict:
    project_dir = project_dir.resolve()
    config_path = project_dir / "pypsp.toml"
    if not config_path.is_file():
        raise ConfigError(f"missing {config_path}; run 'pypsp new' or create pypsp.toml")
    try:
        with config_path.open("rb") as handle:
            data = tomllib.load(handle)
    except (OSError, tomllib.TOMLDecodeError) as exc:
        raise ConfigError(f"could not read {config_path}: {exc}") from exc
    project = data.get("project", {})
    build = data.get("build", {})
    name = project.get("name", project_dir.name)
    title = project.get("title", name)
    entry = project.get("entry", "main.py")
    if (not isinstance(name, str) or not name or name in {".", ".."}
            or "/" in name or "\\" in name or "\x00" in name
            or any(ord(character) < 32 for character in name)):
        raise ConfigError("project.name must be a non-empty directory-safe string")
    if not isinstance(entry, str) or not entry or "\\" in entry:
        raise ConfigError("project.entry must be a relative path inside the project")
    entry_path = Path(entry)
    if entry_path.is_absolute() or ".." in entry_path.parts or entry_path == Path("."):
        raise ConfigError("project.entry must be a relative path inside the project")
    entry = entry_path.as_posix()
    firmware = str(build.get("firmware", "600"))
    if not firmware.isdigit() or int(firmware) <= 0:
        raise ConfigError("build.firmware must be a positive numeric PSP firmware version")
    large_memory = build.get("large_memory", False)
    if not isinstance(large_memory, bool):
        raise ConfigError("build.large_memory must be true or false")
    return {
        "project_dir": project_dir,
        "name": name,
        "title": title if isinstance(title, str) and title else name,
        "version": str(project.get("version", "01.00")),
        "entry": entry,
        "firmware": firmware,
        "large_memory": large_memory,
    }
