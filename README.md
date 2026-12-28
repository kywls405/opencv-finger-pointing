# OpenCV Finger Pointing and Object Selection

A C++ / OpenCV system that estimates an index finger's pointing direction from webcam frames and highlights the connected edge of the indicated object. The pipeline combines optical flow, image gradients, and breadth-first search (BFS).

[![Recorded webcam demonstration: finger direction and connected object-edge selection](docs/images/project-overview.webp)](docs/images/project-overview.webp)

*Recorded webcam demonstration: finger direction and connected object-edge selection.*

[Algorithm](docs/algorithm.md) · [Build](docs/reproducibility.md) · [Validation](docs/validation.md)

Developed as a university term project for **Advanced Electrical and Electronic Design and Software Practice**. The final presentation was delivered on **30 November 2026**.

## Demonstration

The lead image and examples below are taken from the final presentation.

<details>
<summary>More recorded selection examples</summary>

| Scissors selection | Figure selection |
| --- | --- |
| ![Pointing toward the scissors and highlighting its connected edge](docs/images/demo/demo-1.png) | ![Pointing toward the figure and highlighting its connected edge](docs/images/demo/demo-2.png) |
| **Laptop selection** | **Basketball selection** |
| ![Pointing toward the laptop and highlighting its connected edge](docs/images/demo/demo-3.png) | ![Pointing toward the basketball and highlighting its connected edge](docs/images/demo/demo-4.png) |

</details>

| Overlay | Meaning |
| --- | --- |
| Blue rectangle | Tracked hand region of interest (ROI) |
| Green line | Selected finger axis |
| Red / blue endpoint | Estimated fingertip / base |
| Yellow line | Estimated pointing direction |
| Magenta pixels | Selected connected object edge |

These examples show the recorded demonstration. They do not establish an accuracy rate or a measured frame rate.

## System overview

```mermaid
flowchart LR
    A[Webcam frames] --> B[Optical flow and motion BFS]
    B --> C[Dynamic hand ROI and motion mask]
    C --> D[Gradient edge pairs and midpoint BFS]
    D --> E[Finger axis and tip/base estimation]
    E --> F[Pointing ray]
    A --> G[Full-frame gradient edges]
    F --> H[Connected object edge selection]
    G --> H
```

- **Hand detection:** Farneback optical flow identifies moving points. An 8-neighbor BFS selects the largest motion component and updates the hand ROI.
- **Finger detection:** Opposing gradient edges produce midpoint candidates. Orientation-aware BFS groups them into finger-axis candidates, filtered by length, linearity, and motion-mask overlap.
- **Direction estimation:** Gradient responses near the two axis endpoints distinguish tip and base. The base-to-tip vector defines the pointing ray.
- **Object selection:** The first edge outside the hand ROI seeds an 8-neighbor BFS. Components that reach the image boundary are rejected; accepted edges are highlighted.

See [algorithm notes](docs/algorithm.md) for the implementation map, parameters, and intermediate images.

## Repository layout

```text
.
|-- assets/samples/       Four hand-pose reference BMP images
|-- config/              Example for local OpenCV configuration
|-- docs/                Algorithm, build, validation, and asset notes
|   `-- images/          Presentation photos and intermediate captures
|-- src/                 Original final C++ implementation
|-- vs/                  Visual Studio project and filters
`-- Term_Project.sln     Visual Studio solution
```

The final C++ source is preserved byte for byte. Project paths and build settings were reorganized so that the repository does not depend on a developer's absolute directory. Slide decks, the exported PDF, demo recordings, third-party binaries, and build output are excluded from Git.

Image origins and the included reference samples are documented in [asset notes](docs/assets.md).

## Build and run

Validated toolchain: **Windows x64, Visual Studio 2022 (v143), Windows SDK 10, and OpenCV 3.4.5**. Install the **Desktop development with C++** workload and provide the matching OpenCV x64 libraries.

In a Developer PowerShell for Visual Studio:

```powershell
git clone https://github.com/kywls405/opencv-finger-pointing.git
cd opencv-finger-pointing
Copy-Item config/OpenCV.local.props.example config/OpenCV.local.props
```

Set `OpenCVRoot` in the copied file to your OpenCV **build** directory, such as `C:\opencv\build`, then build and run:

```powershell
msbuild Term_Project.sln /m /p:Configuration=Release /p:Platform=x64
.\build\x64\Release\Term_Project.exe
```

The matching OpenCV runtime DLL is copied next to the executable during the build. The application opens camera index `0` and displays the main result plus intermediate processing windows.

| Key | Action |
| --- | --- |
| `r` | Reset the hand ROI and finger state |
| `Esc` | Exit |

Keep the camera, background, and target objects still. Move a hand with only the index finger extended to initialize tracking, then point toward an object. See [build and reproducibility notes](docs/reproducibility.md) for configuration, troubleshooting, and camera behavior.

## Limitations

- Hand pose and low contrast between the hand and background can weaken edge-pair detection.
- Other fingers can interfere with axis selection or reverse the tip/base estimate.
- Broken object edges can split a target; connected background edges can merge with it or cause rejection.
- Motion-based initialization assumes the dominant moving region is the user's hand or arm.
- Quantitative accuracy, frame rate, and robustness across the four hand poses have not been established.

The presentation proposes improved edge-pair and fingertip search conditions, temporal stabilization, and quantitative evaluation as future work. See [validation status](docs/validation.md) for the checks performed during repository preparation.
