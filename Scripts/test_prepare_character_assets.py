"""Regression checks for the small glTF edits used by the wardrobe importer."""

from __future__ import annotations

import struct
import unittest

from prepare_character_assets import materialize_implicit_zero_morphs, materialize_sparse_morphs


class SparseMorphPreparationTests(unittest.TestCase):
    def test_sparse_overrides_are_expanded_and_implicit_targets_are_zero_filled(self) -> None:
        # Two VEC3 float records with a 16-byte source stride, followed by one
        # sparse byte index and one tightly packed VEC3 override.
        binary = bytearray()
        binary.extend(struct.pack("<4f", 1.0, 2.0, 3.0, 99.0))
        binary.extend(struct.pack("<4f", 4.0, 5.0, 6.0, 99.0))
        binary.extend(b"\x01\0\0\0")
        binary.extend(struct.pack("<3f", 9.0, 8.0, 7.0))
        metadata = {
            "buffers": [{"byteLength": len(binary)}],
            "bufferViews": [
                {"buffer": 0, "byteOffset": 0, "byteLength": 32, "byteStride": 16},
                {"buffer": 0, "byteOffset": 32, "byteLength": 1},
                {"buffer": 0, "byteOffset": 36, "byteLength": 12},
            ],
            "accessors": [
                {
                    "bufferView": 0,
                    "componentType": 5126,
                    "count": 2,
                    "type": "VEC3",
                    "sparse": {
                        "count": 1,
                        "indices": {"bufferView": 1, "componentType": 5121},
                        "values": {"bufferView": 2},
                    },
                },
                {"componentType": 5126, "count": 2, "type": "VEC3"},
            ],
            "meshes": [{"primitives": [{"targets": [{"POSITION": 0}, {"POSITION": 1}]}]}],
        }

        dense_binary, sparse_count = materialize_sparse_morphs(metadata, bytes(binary))
        dense_binary, zero_count = materialize_implicit_zero_morphs(metadata, dense_binary)

        self.assertEqual(sparse_count, 1)
        self.assertEqual(zero_count, 1)
        self.assertNotIn("sparse", metadata["accessors"][0])
        sparse_accessor = metadata["accessors"][0]
        sparse_start = metadata["bufferViews"][sparse_accessor["bufferView"]]["byteOffset"]
        self.assertEqual(
            struct.unpack_from("<6f", dense_binary, sparse_start),
            (1.0, 2.0, 3.0, 9.0, 8.0, 7.0),
        )
        zero_accessor = metadata["accessors"][1]
        zero_start = metadata["bufferViews"][zero_accessor["bufferView"]]["byteOffset"]
        self.assertEqual(struct.unpack_from("<6f", dense_binary, zero_start), (0.0,) * 6)
        self.assertEqual(metadata["buffers"][0]["byteLength"], len(dense_binary))


if __name__ == "__main__":
    unittest.main()
