"""Structural checks for component-runtime preparation, without game assets."""
import copy
import unittest
from pvztool.animation.component_audit import audit_props

class ComponentAudit(unittest.TestCase):
    def setUp(self):
        self.props={'frameMax':2,'frameRate':12.0,'frameOffsets':[0,1],'frameCounts':[1,1],
          'sliceMediaIds':[0,1],'sliceLayerIds':[3,1],'sliceDrawOrders':[0,2],
          'sliceFlags':[0,7],'sliceKeys':[1,2],'sliceTransforms':[1,0,0,1,5,6]*2,
          'sliceAlpha':[1,.5],'clips':{'__dict__':{'"Walk"':[0,1]}},
          'events':[[],[{'__dict__':{'"Command"':'smash','"Argument"':'x'}}]]}
        self.rects=[(0,0,8,9),(8,0,4,5)]
    def test_preserves_events_and_keeps_page_out_of_sort_policy(self):
        before=copy.deepcopy(self.props)
        report=audit_props(self.props,self.rects,[8,0])
        self.assertEqual(report['events'],[{'frame':1,'command':'smash','argument':'x'}])
        self.assertEqual(report['atlas']['referenced_pages'],[0,8])
        self.assertEqual(report['policy']['draw_sort_in_existing_extractor'],['layer_id','draw_order'])
        self.assertEqual(report['slice_flags_histogram'],{'0':1,'7':1})
        self.assertEqual(self.props,before)
    def test_rejects_truncated_transform_and_bad_frame_ranges(self):
        for key,value in [('sliceTransforms',[1]),('frameOffsets',[0,99]),('clips',{'Walk':[0,2]})]:
            props=copy.deepcopy(self.props);props[key]=value
            with self.subTest(key=key),self.assertRaises(ValueError):audit_props(props,self.rects,[0,1])
    def test_reports_degenerate_and_invalid_media_without_reinterpreting_flags(self):
        self.props['sliceMediaIds'][1]=-1;self.props['sliceTransforms'][-6:]=[0]*6
        report=audit_props(self.props,self.rects,[0,1])
        self.assertEqual(report['edge_cases']['invalid_media_references'],1)
        self.assertEqual(report['edge_cases']['degenerate_transforms'],1)
    def test_rejects_nonfinite_data(self):
        self.props['sliceAlpha'][0]=float('nan')
        with self.assertRaises(ValueError):audit_props(self.props,self.rects,[0,1])

if __name__=='__main__':unittest.main()
