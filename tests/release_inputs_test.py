#!/usr/bin/env python3
"""Exercise package provenance and loader-path checks on private fixtures."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from release_inputs import clean_commit, git, patched_inputs, verify_inputs
from runtime_payload import check_elf_paths


class ReleaseInputsTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.repo = self.root / 'fixture'
        self.repo.mkdir()
        git(self.repo, 'init', '--quiet', '--template=')
        self.source = self.repo / 'file'
        self.source.write_text('original\n')
        git(self.repo, 'add', 'file')
        git(self.repo, '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
            '-c', 'core.hooksPath=/dev/null', 'commit', '--quiet', '--no-gpg-sign', '-m', 'fixture')

    def test_dirty_and_staged_files(self):
        clean_commit(self.repo)
        self.source.write_text('local edit')
        with self.assertRaises(RuntimeError):
            clean_commit(self.repo)
        git(self.repo, 'add', 'file')
        with self.assertRaises(RuntimeError):
            clean_commit(self.repo)

    def test_patch_hash_mismatch(self):
        with self.assertRaisesRegex(RuntimeError, 'Patch hash mismatch'):
            verify_inputs(self.repo, {'patches': {'file': '0' * 64}}, runtime=False)

    def test_expected_patches_keep_real_index_untouched(self):
        self.source.write_text('patched\n')
        patch = self.root / 'fixture.patch'
        patch.write_text(git(self.repo, 'diff') + '\n')
        before = git(self.repo, 'status', '--porcelain')
        patched_inputs(self.repo, [patch])
        self.assertEqual(git(self.repo, 'status', '--porcelain'), before)
        self.source.write_text('unrecorded\n')
        with self.assertRaises(RuntimeError):
            patched_inputs(self.repo, [patch])
        self.source.write_text('patched\n')
        (self.repo / 'extra').touch()
        with self.assertRaises(RuntimeError):
            patched_inputs(self.repo, [patch])

    def test_elf_search_paths(self):
        stage = self.root / 'stage/lib'
        stage.mkdir(parents=True)
        for search in ('$ORIGIN:$ORIGIN/lib', '$ORIGIN:', '/build/tree', ':::', '$ORIGIN/../extra'):
            subprocess.run(['cc', '-shared', '-x', 'c', '-', '-Wl,-rpath,' + search, '-o', stage / 'fixture.so'],
                           input='int fixture(void) { return 1; }', check=True, text=True)
            if search == '$ORIGIN:$ORIGIN/lib':
                check_elf_paths(stage.parent)
            else:
                with self.assertRaises(RuntimeError):
                    check_elf_paths(stage.parent)


if __name__ == '__main__':
    unittest.main()
