from __future__ import annotations

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from pypsp.builder import build_project
from pypsp.cli import new_project


@unittest.skipUnless(
    os.environ.get("PYPSP_NATIVE_TEST") == "1"
    and shutil.which("psp-gcc") is not None
    and shutil.which("psp-objdump") is not None,
    "set PYPSP_NATIVE_TEST=1 with a PSP cross-toolchain to run",
)
class NativeBuildTests(unittest.TestCase):
    def test_project_builds_allegrex_eboot(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            project = new_project("NativeTest", parent=Path(temporary))
            result = build_project(project, clean=True)
            eboot = result["eboot"]
            self.assertEqual(eboot.read_bytes()[:4], b"\x00PBP")
            elf = project / "build" / "pypsp.elf"
            description = subprocess.run(
                ["psp-objdump", "-f", str(elf)],
                check=True, capture_output=True, text=True,
            ).stdout
            self.assertIn("elf32-littlemips", description)
            self.assertIn("allegrex", description)


if __name__ == "__main__":
    unittest.main()
