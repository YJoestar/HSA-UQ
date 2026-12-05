import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "fea" / "calculix"))

from msh2inp import gmsh27_to_calculix_c3d20, identify_bc_nodes, write_inp


def sample_hex_nodes():
    corners = {
        1: (0.0, 0.0, 0.0),
        2: (1.0, 0.0, 0.0),
        3: (1.0, 1.0, 0.0),
        4: (0.0, 1.0, 0.0),
        5: (0.0, 0.0, 1.0),
        6: (1.0, 0.0, 1.0),
        7: (1.0, 1.0, 1.0),
        8: (0.0, 1.0, 1.0),
    }
    gmsh_edge_pairs = (
        (0, 1), (3, 0), (0, 4), (1, 2), (1, 5), (2, 3),
        (2, 6), (3, 7), (4, 5), (7, 4), (5, 6), (6, 7),
    )
    nodes = dict(corners)
    for tag, (first, second) in enumerate(gmsh_edge_pairs, start=9):
        start = corners[first + 1]
        end = corners[second + 1]
        nodes[tag] = tuple((start[axis] + end[axis]) / 2.0 for axis in range(3))
    nodes.update({tag: (0.5, 0.5, 0.5) for tag in range(21, 28)})
    return nodes


class MeshConversionTests(unittest.TestCase):
    def test_quadratic_hex_reorders_edges_to_calculix_order(self):
        gmsh_nodes = list(range(1, 28))
        self.assertEqual(
            gmsh27_to_calculix_c3d20(gmsh_nodes, sample_hex_nodes()),
            [*range(1, 9), 9, 12, 14, 10, 17, 19, 20, 18, 11, 13, 15, 16],
        )

    def test_converter_omits_unused_face_and_body_nodes(self):
        nodes = sample_hex_nodes()
        elements = [(1, list(range(1, 28)))]
        fixed, loaded, _, _ = identify_bc_nodes(nodes, elements)

        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "mesh.inp"
            write_inp(
                nodes,
                [(1, gmsh27_to_calculix_c3d20(elements[0][1], nodes))],
                path,
                fixed,
                loaded,
                0.01,
            )
            node_section = path.read_text().split("*NODE\n", 1)[1].split(
                "*ELEMENT", 1)[0]
            written_tags = [int(line.split(",", 1)[0])
                            for line in node_section.splitlines()]

        self.assertEqual(written_tags, list(range(1, 21)))


if __name__ == "__main__":
    unittest.main()
