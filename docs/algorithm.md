# Algorithm notes

The implementation is in [Term_Project.cpp](../src/Term_Project.cpp). The following map describes the final source and the final presentation.

## Function map

| Stage | Functions | Output |
| --- | --- | --- |
| Frame processing and tracking | `Hand_Tracking`, `BFS`, `Fill_MotionMask` | Hand ROI and filled motion mask |
| Image derivatives | `Gradient`, `Magnitude`, `Orientation` | Gradient magnitude and angle |
| Finger-axis candidates | `Hand_Gradient`, `Edge_Pair`, `BFS_Midpoint` | Selected axis endpoints |
| Endpoint classification | `Tip_Gradient` | Tip/base response |
| Pointing and target selection | `Pointing_Direction`, `Object_Gradient`, `Object_BFS` | Pointing ray and connected object edge |

## 1. Hand region from motion

Farneback optical flow estimates motion between consecutive grayscale frames. The implementation samples motion every five pixels and keeps vectors whose magnitude exceeds the threshold. An 8-neighbor BFS selects the component containing the most valid sampled points.

The component's coordinates after motion displacement define the ROI. A margin expands it while keeping it inside the frame. A partial-motion check avoids shrinking an existing ROI around only part of a previously detected finger. Motion points paint a local mask, and a 4-neighbor flood fill from the ROI boundary fills enclosed holes.

## 2. Finger axis from paired edges

The hand ROI is convolved with horizontal and vertical 3x3 derivative masks. Gradient angles are represented over 0 to 360 degrees. For each sufficiently strong local maximum, the algorithm searches for an opposing edge with approximately opposite gradient orientation and records the pair's midpoint.

Midpoints are grouped by spatial proximity and orientation. Each candidate component uses its farthest pair of points as axis endpoints. Length, average point-to-axis distance, and overlap with the motion mask filter candidates. Greater overlap is preferred; length breaks ties.

| Gradient magnitude | Paired-edge midpoints |
| --- | --- |
| ![Hand ROI gradient magnitude](images/stages/02_Hand_Magnitude.png) | ![Midpoints detected between opposing hand edges](images/stages/04_Hand_Edge_Pair.png) |

## 3. Tip/base and pointing direction

`Tip_Gradient` searches around each axis endpoint. It combines gradient magnitude with the absolute directional similarity between the gradient and the axis. A minimum response and a minimum response difference are required before classifying tip and base.

The base-to-tip vector is normalized and extended until it reaches the frame boundary. The hand ROI is excluded from object-edge intersection checks.

![Estimated finger axis, endpoints, and pointing direction](images/stages/03_Pointing_Direction.png)

## 4. Connected object edge

Full-frame gradient magnitude produces a binary edge image. The first edge encountered by the ray outside the hand ROI seeds an 8-neighbor BFS. If that component reaches the frame boundary rejection zone, it is rejected. Otherwise, the connected pixels are highlighted in magenta.

| Full-frame edges | Selected object |
| --- | --- |
| ![Full-frame object edge image](images/stages/02_Object_Edge.png) | ![Final connected object-edge selection](images/stages/05_Final_Object_Selection.png) |

This output is a connected edge component. Its completeness depends on object-edge continuity and separation from background edges.

## Parameters preserved from the source

| Stage | Parameter | Value |
| --- | --- | --- |
| Optical flow | Farneback arguments after input/output | `0.4, 1, 12, 2, 8, 1.2, 0` |
| Motion | Sampling stride / magnitude threshold | 5 px / 2.0 |
| ROI | Minimum sampled motion points / margin | 50 / 15 px |
| Motion mask | Paint radius | 5 px |
| Gradient | Magnitude threshold | 40.0 |
| Edge pair | Search distance | 8 to 30 px |
| Edge pair | Allowed deviation from opposite orientation | 25 degrees |
| Midpoint BFS | Spatial search radius / angle tolerance | 3 px / 30 degrees |
| Axis | Minimum midpoint count / minimum length | 15 / 35 px |
| Axis | Maximum mean perpendicular distance | 4 px |
| Axis | Minimum motion-mask overlap | 0.5 |
| Endpoint | Minimum response / relative response difference | 40.0 / 0.15 |
| Tip search | Forward / backward / lateral range | 0.4 / 0.1 / 0.1 times axis length |
| Tip search | Minimum absolute directional similarity | 0.866 |

These are implementation settings, not calibrated performance guarantees. They remain in the original C++ functions.

## Evaluation limits

The final presentation identifies sensitivity to hand pose and contrast, interference from other fingers, and dependence on connected object edges. Its proposed next steps are better search conditions, temporal stabilization, and quantitative evaluation across poses and backgrounds. The stored screenshots support qualitative inspection; they are not a labeled benchmark.
