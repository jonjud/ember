from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class DocumentationBundleTests(unittest.TestCase):
    def test_bundle_contains_only_catalog_pages_and_catalog(self) -> None:
        cmake, repository = sys.argv[1], Path(sys.argv[2])
        docs = repository / "docs"
        script = repository / "tools" / "PackageDocumentation.cmake"
        with tempfile.TemporaryDirectory(prefix="ember-docs-bundle-") as temporary:
            destination = Path(temporary) / "documentation"
            subprocess.run(
                [
                    cmake,
                    f"-DDOCS_SOURCE={docs}",
                    f"-DDOCS_DEST={destination}",
                    "-P",
                    str(script),
                ],
                check=True,
                capture_output=True,
                text=True,
            )

            catalog = json.loads((docs / "knowledge-hub" / "catalog.json").read_text(encoding="utf-8"))
            expected = {"knowledge-hub/catalog.json"}
            expected.update(page["path"] for page in catalog["pages"])
            actual = {
                path.relative_to(destination).as_posix()
                for path in destination.rglob("*")
                if path.is_file()
            }
            self.assertEqual(expected, actual)
            self.assertFalse((destination / "dev").exists())
            self.assertFalse((destination / "knowledge-hub" / "templates").exists())


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]], verbosity=2)
