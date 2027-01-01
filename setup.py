"""Setuptools hook for shipping the PSP cross-build resources in wheels."""
from __future__ import annotations

from pathlib import Path
import shutil

from setuptools import setup
from setuptools.command.build_py import build_py


FRAMEWORK_INPUTS = (
    Path("native") / "psp",
    Path("third_party") / "micropython",
    Path("tools"),
)


class BuildPyWithFramework(build_py):
    """Copy build-time resources into the installed pypsp package.

    The resources are deliberately kept at the repository root during
    development.  A wheel needs them below pypsp/ so framework_root() can find
    them without relying on the original checkout.
    """

    def _framework_output(self) -> Path:
        return Path(self.build_lib) / "pypsp" / "_framework"

    def run(self) -> None:
        super().run()
        if self.editable_mode:
            return
        source_root = Path(__file__).resolve().parent
        output_root = self._framework_output()
        ignore = shutil.ignore_patterns("__pycache__", "*.pyc", ".git")
        for relative in FRAMEWORK_INPUTS:
            source = source_root / relative
            if not source.is_dir():
                raise RuntimeError(f"missing framework resource directory: {source}")
            shutil.copytree(source, output_root / relative, dirs_exist_ok=True, ignore=ignore)

    def get_outputs(self, include_bytecode: bool = True) -> list[str]:
        outputs = super().get_outputs(include_bytecode)
        if self.editable_mode:
            return outputs
        framework = self._framework_output()
        if framework.is_dir():
            outputs.extend(str(path) for path in sorted(framework.rglob("*")) if path.is_file())
        return outputs


setup(cmdclass={"build_py": BuildPyWithFramework})
