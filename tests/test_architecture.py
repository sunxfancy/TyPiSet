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
