import math
import unittest
from unittest.mock import patch
from pvztool.animation.follow_layer import follow_pose, child_transform, follow_pose_or_previous
from pvztool.animation.anime_extract import raster_frame
from PIL import Image
from pvztool.animation.rebake_plant_giants import scene_nodes


class FollowLayerTests(unittest.TestCase):
    def test_first_source_slice_even_when_hidden(self):
        props = {"frameOffsets": [0], "frameCounts": [3],
                 "sliceLayerIds": [32, 32, 3], "sliceDrawOrders": [7, 8, 32],
                 "sliceTransforms": [1,0,0,1,10,20, 1,0,0,1,30,40, 1,0,0,1,50,60]}
        self.assertEqual(follow_pose(props, 0, 32)[4:], (10, 20))
        self.assertIsNone(follow_pose(props, -1, 32))
        self.assertIsNone(follow_pose(props, 0, 100))

    def test_draw_order_fallback(self):
        props = {"frameOffsets": [0], "frameCounts": [1], "sliceLayerIds": [4],
                 "sliceDrawOrders": [21], "sliceTransforms": [1,0,0,1,5,6]}
        self.assertEqual(follow_pose(props, 0, 21)[4:], (5, 6))

    def test_missing_layer_retains_previous_unless_follow_visibility_enabled(self):
        props = {"frameOffsets": [0], "frameCounts": [0], "sliceLayerIds": [],
                 "sliceDrawOrders": [], "sliceTransforms": []}
        old = (1, 0, 0, 1, 10, 20)
        self.assertEqual(follow_pose_or_previous(props, 0, 21, old), old)
        self.assertIsNone(follow_pose_or_previous(props, 0, 21, old, True))

    def test_packed_scene_name_flags(self):
        data = {"node_count": 1, "names": ["Root", "property"], "variants": [17],
                "nodes": [-1, -1, 0, 0x40000, -1, 1, 1, 0, 0]}
        with patch("pvztool.animation.rebake_plant_giants._bundled", return_value=data):
            self.assertEqual(scene_nodes(b""), [("Root", {"property": 17})])

    def test_attached_raster_transform(self):
        class Atlas:
            def layer(self, page):
                return Image.new("RGBA", (1, 1), (255, 0, 0, 255))
        props = {"frameOffsets": [0], "frameCounts": [1], "sliceMediaIds": [0],
                 "sliceLayerIds": [1], "sliceDrawOrders": [0], "sliceAlpha": [1],
                 "sliceTransforms": [1, 0, 0, 1, 0, 0]}
        image = raster_frame(props, Atlas(), 0, [(0, 0, 1, 1)], [0],
                             0, 0, 5, 5, stage_transform=(1, 0, 0, 1, 2, 3))
        self.assertEqual(image.getpixel((2, 3)), (255, 0, 0, 255))
        self.assertEqual(image.getpixel((0, 0))[3], 0)

    def test_rotation_mirror_and_child_offset(self):
        # Layer scale and skew are deliberately not inherited.
        t = child_transform((0, 2, -3, 0, 10, 20), (-1, 1), (2, 3))
        expected = (0, -1, -1, 0, 7, 18)
        for got, want in zip(t, expected):
            self.assertAlmostEqual(got, want)

if __name__ == "__main__":
    unittest.main()
