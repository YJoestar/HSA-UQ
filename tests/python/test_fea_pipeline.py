import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "fea"))

from pipeline import MESH_SIZES, generate_2d_geo


class FeaPipelineGeometryTests(unittest.TestCase):
    def generate_geo(self, mesh, with_fillet):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        path = Path(directory.name) / "profile.geo"
        generate_2d_geo(MESH_SIZES[mesh], with_fillet, str(path))
        return path.read_text(encoding="utf-8")

    def test_refined_mesh_is_fine_locally_and_coarser_in_far_field(self):
        geo = self.generate_geo("refined", True)

        self.assertIn("lc_geo = 1.0;", geo)
        self.assertIn("Field[1].VIn = 0.5;", geo)
        self.assertIn("Field[1].VOut = 1.0;", geo)
        self.assertIn("Field[1].XMin = 22.0;", geo)
        self.assertIn("Field[1].XMax = 50.0;", geo)
        self.assertIn("Field[1].YMin = 42.0;", geo)
        self.assertIn("Field[1].YMax = 66.0;", geo)
        self.assertIn("Background Field = 1;", geo)

    def test_coarse_and_medium_meshes_keep_uniform_size(self):
        for mesh, size in (("coarse", 2.0), ("medium", 1.0)):
            with self.subTest(mesh=mesh):
                geo = self.generate_geo(mesh, False)
                self.assertIn(f"lc_geo = {size};", geo)
                self.assertNotIn("Background Field", geo)


if __name__ == "__main__":
    unittest.main()
