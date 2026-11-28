from pathlib import Path
import tempfile
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "packaging"))
import release_assets as assets


class ReleaseAssetsTest(unittest.TestCase):
    def test_versions(self):
        self.assertEqual(assets.parse_version('v1.2.3').debian, '1.2.3')
        self.assertEqual(assets.parse_version('v1.2.3-beta.4').debian, '1.2.3~beta.4')
        self.assertEqual(assets.parse_version('v1.2.3-beta.4').rpm_release, '0.beta.4')
        for invalid in ['beta.1', 'v01.2.3', 'v1.2.3;echo', 'v1.2.3-beta.04', 'v1.2.3\n']:
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                assets.parse_version(invalid)

    def test_verifier_blocks_incomplete_wrong_sha_and_corrupt_artifacts(self):
        tag, sha = 'v1.2.3', 'a' * 40
        candidates = {
            'windows-x64': ('windows-x64.exe',), 'macos-arm64': ('macos-arm64.dmg', 'macos-arm64.pkg'),
            'ubuntu-amd64': ('ubuntu24.04-amd64.deb',), 'debian-arm64': ('debian12-arm64.deb',),
            'el9-x86_64': ('el9-x86_64.rpm',),
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for stage, suffixes in candidates.items():
                folder = root / stage
                folder.mkdir()
                for suffix in suffixes:
                    (folder / f'Speedball-{tag}-{suffix}').write_bytes(suffix.encode())
                assets.make_manifest(tag, sha, stage, folder)
            self.assertEqual(len(assets.verify(tag, sha, root)), 6)
            with self.assertRaises(ValueError):
                assets.verify(tag, 'b' * 40, root)
            file = root / 'windows-x64' / 'Speedball-v1.2.3-windows-x64.exe'
            file.write_bytes(b'corrupt')
            with self.assertRaises(ValueError):
                assets.verify(tag, sha, root)
            file.unlink()
            with self.assertRaises(ValueError):
                assets.verify(tag, sha, root)
            file.write_bytes(b'windows-x64.exe')
            (root / 'ubuntu-amd64' / file.name).write_bytes(file.read_bytes())
            with self.assertRaises(ValueError):
                assets.verify(tag, sha, root)


if __name__ == '__main__':
    unittest.main()
