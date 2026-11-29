import hashlib
import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
SKILL = HERE.parents[1]
COMPONENT = SKILL / "assets/knob_ota"


class NativeTests(unittest.TestCase):
    def test_blank_selector_matches_qualified_first_install(self):
        spec = importlib.util.spec_from_file_location("selector", SKILL / "scripts/first_boot_selector.py")
        selector = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(selector)
        image = selector.new_selector(b"\xff" * 8192)
        self.assertEqual(hashlib.sha256(image).hexdigest(),
                         "7c0e7928b9f8d90fd5b0d4dcf7bf325674bf4367576345e4789c032e5475741f")
        with self.assertRaises(ValueError):
            selector.new_selector(image)

    def test_ota_transaction_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for header in ["esp_err.h", "esp_app_desc.h", "esp_ota_ops.h", "mbedtls/sha256.h", "nvs.h"]:
                file = root / header
                file.parent.mkdir(exist_ok=True)
                file.write_text('#include "platform.h"\n')
            out = root / "check"
            subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-I", str(HERE / "ota"),
                            "-I", str(root), "-I", str(COMPONENT / "include"), str(COMPONENT / "knob_ota.c"),
                            str(HERE / "ota/check.c"), "-o", str(out)], check=True)
            subprocess.run([str(out)], check=True)


if __name__ == "__main__":
    unittest.main()
