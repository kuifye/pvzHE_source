"""Integer-frame child attachment semantics from AdobeAnimateSprite.UpdateChild.

The parent pose is read even when its layer is hidden: visibility controls
drawing, not the animation track used by child attachments.
"""
import math


def follow_pose(props, frame, layer):
    """Return first matching layer pose, with original draw-order fallback.

    AdobeAnimateDefinitionCache.BuildCpuPoseTrack selects the first matching
    slice in source order, not the last or the visually frontmost one.
    """
    offsets, counts = props["frameOffsets"], props["frameCounts"]
    if frame < 0 or frame >= len(offsets):
        return None
    start, count = int(offsets[frame]), int(counts[frame])
    layers, orders = props["sliceLayerIds"], props["sliceDrawOrders"]
    transforms = props["sliceTransforms"]
    for values in (layers, orders):
        for i in range(start, start + count):
            if i < len(values) and int(values[i]) == layer and i * 6 + 6 <= len(transforms):
                return tuple(float(x) for x in transforms[i * 6:i * 6 + 6])
    return None


def child_transform(pose, scale, offset, offset_rotate=0.0):
    """Child stage transform: follow translation/rotation, preserve child scale.

    The parent's visual offset cancels when coordinates are expressed in its
    unshifted animation stage. Child offset is in the child's local coordinates.
    The source deliberately does not inherit the followed layer's scale/skew.
    """
    angle = math.atan2(pose[1], pose[0]) + offset_rotate
    cs, sn = math.cos(angle), math.sin(angle)
    sx, sy = scale
    a, b, c, d = cs * sx, sn * sx, -sn * sy, cs * sy
    ox, oy = offset
    return (a, b, c, d, pose[4] + a * ox + c * oy,
            pose[5] + b * ox + d * oy)


def follow_pose_or_previous(props, frame, layer, previous, use_follow_visible=False):
    """Direct children keep their previous transform when the pose is absent.

    UpdateChild hides a missing pose only when useFollowVisible is set. On the
    first frame a caller may supply the node's previous animation pose.
    """
    pose = follow_pose(props, frame, layer)
    if pose is not None:
        return pose
    return None if use_follow_visible else previous
