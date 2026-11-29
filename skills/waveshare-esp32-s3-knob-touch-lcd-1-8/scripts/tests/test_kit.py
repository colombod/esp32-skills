"""The installed kit must preserve every compiled byte except the new dial's blank selector."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from first_install_kit import package


class FactoryKit(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.build = self.root / "build"
        self.kit = self.root / "kit"
        (self.build / "config").mkdir(parents=True)
        config = {"BOOTLOADER_APP_ROLLBACK_ENABLE": True, "ESPTOOLPY_FLASHSIZE": "16MB"}
        (self.build / "config/sdkconfig.json").write_text(json.dumps(config))
        settings = {"flash_mode": "dio", "flash_size": "16MB", "flash_freq": "80m"}
        files = {}
        self.manifest = {"flash_settings": settings, "extra_esptool_args": {"chip": "esp32s3"},
                         "flash_files": files, "write_flash_args": ["--flash_mode", "dio", "--flash_freq",
                                                                  "80m", "--flash_size", "16MB"]}
        records = [(1, 2, 0x9000, 0x5000, b"nvs"), (1, 0, 0xe000, 8192, b"otadata"),
                   (0, 16, 0x10000, 0x400000, b"app0"), (0, 17, 0x410000, 0x400000, b"app1"),
                   (1, 129, 0x810000, 0x7f0000, b"storage")]
        table = b"".join(struct.pack("<HBBII16sI", 0x50aa, *row, 0) for row in records)
        footer = b"\xeb\xeb" + b"\xff" * 14 + hashlib.md5(table).digest()
        image = b"\xe9" + bytes(11) + b"\x09\x00" + bytes(10)
        for kind, offset, data in (("app", "0x10000", image + b"app"), ("bootloader", "0x0", image),
                                  ("otadata", "0xe000", b"\xff" * 8192),
                                  ("partition-table", "0x8000", (table + footer).ljust(3072, b"\xff"))):
            name = kind + ".bin"
            (self.build / name).write_bytes(data)
            files[offset] = name
            self.manifest[kind] = {"offset": offset, "file": name, "encrypted": "false"}
        self.save_manifest()

    def save_manifest(self):
        (self.build / "flasher_args.json").write_text(json.dumps(self.manifest))

    def test_blank_source_becomes_bootable_kit(self):
        package(self.build, self.kit)
        for part in ("app.bin", "bootloader.bin", "partition-table.bin"):
            self.assertEqual((self.kit / part).read_bytes(), (self.build / part).read_bytes())
        self.assertEqual((self.build / "otadata.bin").read_bytes(), b"\xff" * 8192)
        self.assertEqual(hashlib.sha256((self.kit / "otadata.bin").read_bytes()).hexdigest(),
                         "7c0e7928b9f8d90fd5b0d4dcf7bf325674bf4367576345e4789c032e5475741f")
        with self.assertRaises(FileExistsError):
            package(self.build, self.kit)

    def test_undeclared_writes_are_refused(self):
        self.manifest["flash_files"]["0x9000"] = "nvs.bin"
        self.save_manifest()
        with self.assertRaises(ValueError):
            package(self.build, self.kit)
        self.assertFalse(self.kit.exists())

    def test_existing_selector_and_changed_table_are_refused(self):
        for name in ("otadata.bin", "partition-table.bin"):
            path = self.build / name
            original = path.read_bytes()
            path.write_bytes(bytes(len(original)))
            with self.assertRaises(ValueError):
                package(self.build, self.kit)
            self.assertFalse(self.kit.exists())
            path.write_bytes(original)


if __name__ == "__main__":
    unittest.main()
