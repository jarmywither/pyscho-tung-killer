import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import import_csgo_skyboxes as importer


class SkyboxImportTests(unittest.TestCase):
    @staticmethod
    def _rgba_vtf(width, height, color):
        header = bytearray(64)
        header[:4] = b"VTF\0"
        struct.pack_into("<III", header, 4, 7, 2, 64)
        struct.pack_into("<HH", header, 16, width, height)
        struct.pack_into("<H", header, 24, 1)
        struct.pack_into("<I", header, 52, 0)  # RGBA8888
        header[56] = 1
        struct.pack_into("<I", header, 57, 0xFFFFFFFF)
        return bytes(header) + bytes(color) * width * height

    def test_dxt1_solid_red(self):
        block = struct.pack("<HHI", 0xF800, 0x0000, 0)
        rgba = importer.decode_dxt(block, 4, 4, 13)
        self.assertEqual(len(rgba), 64)
        self.assertEqual(rgba[:4], bytes((255, 0, 0, 255)))
        self.assertEqual(rgba[-4:], bytes((255, 0, 0, 255)))

    def test_dxt3_and_dxt5_opaque_alpha(self):
        color = struct.pack("<HHI", 0xF800, 0x0000, 0)
        dxt3 = bytes((255,)) * 8 + color
        dxt5 = bytes((255, 255)) + bytes(6) + color
        self.assertEqual(importer.decode_dxt(dxt3, 4, 4, 14)[:4], bytes((255, 0, 0, 255)))
        self.assertEqual(importer.decode_dxt(dxt5, 4, 4, 15)[:4], bytes((255, 0, 0, 255)))

    def test_vtf_uncompressed_rgba(self):
        data = self._rgba_vtf(1, 1, (10, 20, 30, 255))
        self.assertEqual(importer.decode_vtf(data), (1, 1, bytes((10, 20, 30, 255))))

    def test_cubemap_cross_positions(self):
        decoded = {}
        for face, marker in zip(importer.FACE_SUFFIXES, range(1, 7)):
            decoded[face] = (1, 1, bytes((marker, 0, 0, 255)))
        width, height, rgba = importer.make_cubemap_cross(decoded)
        self.assertEqual((width, height), (4, 3))
        # This checks cross-cell placement, not the still-unvalidated face orientation.
        for face, (col, row) in importer.CROSS_POS.items():
            pixel = (row * width + col) * 4
            self.assertEqual(rgba[pixel], importer.FACE_SUFFIXES.index(face) + 1)

    def test_vpk_directory_archive_read(self):
        payload = b"test-vtf"
        tree = b"vtf\0materials/skybox\0probeft\0"
        tree += struct.pack("<IHHIIH", 0, 0, importer.VPK_DIR_ARCHIVE, 0, len(payload), 0xFFFF)
        tree += b"\0\0\0"  # end filenames, folder, extension
        header = struct.pack("<III", importer.VPK_SIGNATURE, 1, len(tree))
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "pak01_dir.vpk"
            path.write_bytes(header + tree + payload)
            vpk = importer.Vpk(path)
            entry = vpk.entries["materials/skybox/probeft.vtf"]
            self.assertEqual(vpk.read(entry), payload)

    def test_vpk_crc_validation(self):
        expected = b"valid-payload"
        tree = b"bin\0test\0sample\0"
        tree += struct.pack("<IHHIIH", zlib.crc32(expected) & 0xFFFFFFFF, 0, importer.VPK_DIR_ARCHIVE, 0, len(expected), 0xFFFF)
        tree += b"\0\0\0"
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            good = root / "good_dir.vpk"
            good.write_bytes(struct.pack("<III", importer.VPK_SIGNATURE, 1, len(tree)) + tree + expected)
            self.assertEqual(importer.Vpk(good).read(importer.Vpk(good).entries["test/sample.bin"]), expected)

            bad = root / "bad_dir.vpk"
            bad.write_bytes(struct.pack("<III", importer.VPK_SIGNATURE, 1, len(tree)) + tree + b"invalid-payload")
            vpk = importer.Vpk(bad)
            with self.assertRaisesRegex(ValueError, "CRC mismatch"):
                vpk.read(vpk.entries["test/sample.bin"])

    def test_vpk_sidecar_archive_and_preload(self):
        entry = importer.Entry("materials/skybox/sample.vtf", 0, b"pre", 0, 2, 3)
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp) / "pak01_dir.vpk"
            directory.write_bytes(struct.pack("<III", importer.VPK_SIGNATURE, 1, 0))
            directory.with_name("pak01_000.vpk").write_bytes(b"--DATA--")
            vpk = importer.Vpk(directory)
            self.assertEqual(vpk.read(entry), b"preDAT")

    def test_end_to_end_synthetic_sky_vpk(self):
        files = [(f"testsky{face}", self._rgba_vtf(4, 4, (i, 2, 3, 255)))
                 for i, face in enumerate(importer.FACE_SUFFIXES, 1)]
        # One corrupt complete group should be skipped without losing a valid sky in the same VPK.
        files += [(f"brokensky{face}", b"not-a-vtf") for face in importer.FACE_SUFFIXES]
        tree = bytearray(b"vtf\0materials/skybox\0")
        offset = 0
        for stem, payload in files:
            tree += stem.encode() + b"\0"
            tree += struct.pack("<IHHIIH", 0, 0, importer.VPK_DIR_ARCHIVE, offset, len(payload), 0xFFFF)
            offset += len(payload)
        tree += b"\0\0\0"  # end filenames, folder, extension
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            vpk_path = root / "pak01_dir.vpk"
            vpk_path.write_bytes(struct.pack("<III", importer.VPK_SIGNATURE, 1, len(tree)) + tree + b"".join(p for _, p in files))
            output = root / "cs2"
            result = importer.import_from_vpk(vpk_path, output)
            self.assertEqual(len(result), 1)
            self.assertEqual(result[0]["name"], "csgo_legacy_testsky")
            self.assertTrue((output / "materials/skybox/csgo_legacy_testsky.vtex").is_file())
            image = (output / "materials/skybox/csgo_legacy_testsky_cross.tga").read_bytes()
            self.assertEqual(struct.unpack_from("<HH", image, 12), (16, 12))


if __name__ == "__main__":
    unittest.main()
