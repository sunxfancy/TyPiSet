"""Exercise the boundary checks with small, isolated source trees."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from check_architecture import check


class ArchitectureTests(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        (self.root / "src").mkdir()
        (self.root / "include").mkdir()

    def verify(self, files):
        for name, text in files.items():
            (self.root / name).write_text(text, encoding="utf-8")
        return check(self.root, {self.root / "src/paragraph.cpp"},
                     {self.root / "src/script_runtime.cpp"})

    def test_allowed(self):
        self.assertEqual([], self.verify({
            "src/paragraph.cpp": '#include "boxes.hpp"',
            "src/boxes.hpp": "#pragma once",
            "src/script_runtime.cpp": "#include <quickjs.h>",
        }))

    def test_target_ownership_and_storage_boundaries(self):
        errors = self.verify({
            "src/paragraph.cpp": '#include "helper.hpp"',
            "src/helper.hpp": '#include "objects.hpp"',
            "src/script_runtime.cpp": '#include "pagination.hpp"',
            "src/orphan.cpp": "",
        })
        self.assertIn("Missing target for orphan.cpp", errors)
        self.assertIn("forbidden dependency: paragraph.cpp -> helper.hpp -> objects.hpp", errors)
        self.assertIn("forbidden dependency: script_runtime.cpp -> pagination.hpp", errors)

    def test_cli_and_codec_do_not_own_compression(self):
        cli = self.root / "src/main.cpp"
        codec = self.root / "src/format.cpp"
        cli.write_text('#include "compiler_internal.hpp"', encoding="utf-8")
        codec.write_text('#include <zstd.h>', encoding="utf-8")
        self.assertEqual(["forbidden dependency: format.cpp -> zstd.h"],
                         check(self.root, {codec}, set(), {cli}))
        self.assertIn("Multiple targets for main.cpp",
                      check(self.root, {codec}, {cli}, {cli}))

    def test_indirect_dependencies_and_cycles(self):
        errors = self.verify({
            "src/paragraph.cpp": '#include "shared.hpp"',
            "src/shared.hpp": '#include "pagination.hpp"\n#include <quickjs.h>',
            "src/pagination.hpp": '#include "shared.hpp"',
            "src/script_runtime.cpp": '#include "shared.hpp"',
            "include/api.hpp": '#include "../src/shared.hpp"',
        })
        self.assertIn("forbidden dependency: paragraph.cpp -> shared.hpp -> quickjs.h", errors)
        self.assertIn("forbidden dependency: paragraph.cpp -> shared.hpp -> pagination.hpp", errors)
        self.assertIn("Private dependency in public header api.hpp -> shared.hpp", errors)
        self.assertTrue(any(error.startswith("cycle:") for error in errors))


if __name__ == "__main__":
    unittest.main()
