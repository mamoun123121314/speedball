from pathlib import Path
import subprocess
import tempfile
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "packaging"))
import release_assets as assets
import release_publish as publisher


class ReleaseAssetsTest(unittest.TestCase):
    def test_linux_packager_can_query_the_stage_filename(self):
        result = subprocess.run([sys.executable, assets.__file__, 'names', '--version',
                                 'v1.2.3-beta.4', '--stage', 'debian-arm64'],
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), ['Speedball-v1.2.3-beta.4-debian12-arm64.deb'])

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


class PublishGuardTest(unittest.TestCase):
    def test_validates_event_and_branch(self):
        publisher.validate_context('workflow_dispatch', 'refs/heads/main', 'main', 'a' * 40, 'v1.2.3')
        for event, ref in [('push', 'refs/heads/main'), ('workflow_dispatch', 'refs/heads/feature')]:
            with self.assertRaises(ValueError):
                publisher.validate_context(event, ref, 'main', 'a' * 40, 'v1.2.3')

    def test_existing_public_or_different_draft_cannot_be_overwritten(self):
        sha = 'a' * 40
        self.assertIsNone(publisher.validate_existing(sha, None, None))
        with self.assertRaises(ValueError):
            publisher.validate_existing(sha, None, sha)
        with self.assertRaises(ValueError):
            publisher.validate_existing(sha, {'draft': False, 'target_commitish': sha}, sha)
        with self.assertRaises(ValueError):
            publisher.validate_existing(sha, {'draft': True, 'target_commitish': 'b' * 40}, None)
        draft = {'id': 42, 'draft': True, 'target_commitish': sha}
        self.assertEqual(publisher.validate_existing(sha, draft, sha), 42)
        with self.assertRaises(ValueError):
            publisher.validate_existing(sha, draft, 'b' * 40)

    def test_unexpected_or_wrong_digest_asset_blocks_draft_resume(self):
        verified = {'candidate.rpm': {'sha256': 'c' * 64, 'size': 5}}
        downloaded = {'name': 'candidate.rpm', 'state': 'uploaded', 'size': 5, 'digest': 'sha256:' + 'c' * 64}
        self.assertEqual(publisher.validate_remote_assets([downloaded], verified), {'candidate.rpm'})
        with self.assertRaises(ValueError):
            publisher.validate_remote_assets([{**downloaded, 'digest': 'sha256:' + 'd' * 64}], verified)
        with self.assertRaises(ValueError):
            publisher.validate_remote_assets([{**downloaded, 'name': 'unknown.rpm'}], verified)


if __name__ == '__main__':
    unittest.main()
