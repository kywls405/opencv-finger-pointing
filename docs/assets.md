# Asset notes

## Presentation photographs

The four README photographs are extracted directly from the embedded PNG images on slide 4, **System Overview (2/2)**, of the final presentation dated 30 November 2026. Their image bytes are unchanged.

| Repository asset | Embedded presentation image | Visible target |
| --- | --- | --- |
| `images/demo/demo-1.png` | `ppt/media/image2.png` | Scissors |
| `images/demo/demo-2.png` | `ppt/media/image3.png` | Figure |
| `images/demo/demo-3.png` | `ppt/media/image4.png` | Laptop |
| `images/demo/demo-4.png` | `ppt/media/image5.png` | Basketball |

The photographs retain the original overlays and framing. The target pictures visible in the scene are experimental props; their depiction does not imply authorship of those designs.

## Intermediate captures

`images/stages/` preserves all 18 PNG captures from the final source folder, with their original filenames and bytes. The numeric prefixes belong to separate capture sequences and should not be treated as one global ordering.

| Topic | Captures |
| --- | --- |
| Gradient and hand features | `01_Hand_ROI`, `02_Hand_Magnitude`, `03_Hand_Orientation`, `04_Hand_Edge_Pair` |
| Midpoint and axis selection | `01_Midpoints`, `02_BFS_Grouping`, `03_Motion_Overlap`, `04_Best_Finger_Axis` |
| Endpoint search | `01_Tip_Search_Region`, `02_Tip_Base`, `01_Gradient_Response`, `02_Tip_Base_Detection`, `03_Pointing_Direction` |
| Object selection | `01_Grayscale_Image`, `02_Object_Edge`, `03_First_Edge_Point`, `04_Object_BFS`, `05_Final_Object_Selection` |

Each listed capture has the `.png` extension. Selected captures are embedded in the [algorithm notes](algorithm.md).

## Hand reference images

`assets/samples/` contains the four original BMP files:

- `hand_L_back.bmp`
- `hand_L_palm.bmp`
- `hand_R_back.bmp`
- `hand_R_palm.bmp`

They are retained as hand-pose reference material. The live program uses webcam frames and does not load these files. Their existence does not establish measured performance across all four poses.

## Local originals

The original PPTX, exported PDF, MP4 recording, and GIF are retained in the local preparation workspace under `local-materials/`, which is ignored by Git. They are not part of a clone. Only the selected presentation photographs, intermediate captures, and small reference BMP files are published with the code.
