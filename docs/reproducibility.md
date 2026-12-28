# Build and reproducibility

## Environment

| Component | Validated configuration |
| --- | --- |
| Operating system | Windows x64 |
| IDE / compiler | Visual Studio 2022, MSVC v143 |
| SDK | Windows SDK 10 |
| Language mode | C++14 |
| OpenCV | 3.4.5, prebuilt x64 `vc15` distribution |
| Application input | Webcam at index `0` |

Install Visual Studio's **Desktop development with C++** workload. OpenCV is an external dependency; its headers, libraries, and runtime DLLs are not included in this repository.

## Configure OpenCV

Copy the example before opening the solution:

```powershell
Copy-Item config/OpenCV.local.props.example config/OpenCV.local.props
```

Edit `config/OpenCV.local.props` so that `OpenCVRoot` points to the directory containing `include` and `x64`:

```text
C:\opencv\build\
|-- include\opencv2\opencv.hpp
`-- x64\vc15\
    |-- lib\opencv_world345.lib
    |-- lib\opencv_world345d.lib
    |-- bin\opencv_world345.dll
    `-- bin\opencv_world345d.dll
```

The example defines three properties:

| Property | Default | Purpose |
| --- | --- | --- |
| `OpenCVRoot` | `external\opencv\build` under the repository if no local setting exists | OpenCV build directory |
| `OpenCVLibraryVersion` | `345` | Version portion of the world-library filename |
| `OpenCVToolset` | `vc15` | Directory beneath `x64` |

The local property file is ignored by Git. A command-line `OpenCVRoot` overrides the local setting:

```powershell
msbuild Term_Project.sln /m /p:Configuration=Release /p:Platform=x64 /p:OpenCVRoot="C:\opencv\build"
```

Changing a filename property does not establish compatibility with another OpenCV version. Only the environment listed above has been validated.

## Build

Open `Term_Project.sln` in Visual Studio, select **x64**, and choose **Release** or **Debug**. Alternatively, use a Developer PowerShell:

```powershell
msbuild Term_Project.sln /m /p:Configuration=Release /p:Platform=x64
msbuild Term_Project.sln /m /p:Configuration=Debug /p:Platform=x64
```

The project checks for its OpenCV headers, import library, and runtime DLL before compiling. Each configuration uses the matching release or debug library. The runtime DLL is copied next to the executable.

```text
build/
|-- x64/Release/Term_Project.exe
|-- x64/Debug/Term_Project.exe
`-- obj/x64/...
```

All generated files stay under `build/`, which is ignored by Git. The solution exposes only the two x64 configurations supported by the dependency setup.

## Run

```powershell
.\build\x64\Release\Term_Project.exe
```

1. Keep the camera, background, and target objects still.
2. Extend only the index finger and move the hand to initialize the motion-based ROI.
3. Point toward an object whose edge is visible against the background.
4. Press `r` to reacquire the hand region if tracking drifts; press `Esc` to exit.

The main window is `Hand Tracking`. Additional windows show the ROI, motion mask, gradient magnitude and orientation, edge pairs, midpoint grouping, object edges, and object BFS.

`VideoCapture capture(0)` selects the first camera. Changing camera selection currently requires editing that line and rebuilding. The BMP files in `assets/samples/` are reference images and are not read by the live application.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| `msbuild` is not recognized | Use Developer PowerShell for Visual Studio, or open the solution in the IDE. |
| OpenCV header / library error | Check that `OpenCVRoot` ends at `build`, and that the x64 `vc15` distribution is installed. |
| Debug library missing | Provide the matching `opencv_world345d.lib` and DLL, or build Release. |
| DLL load error | Rebuild and confirm the matching world DLL is next to the executable. |
| Application exits without a frame | Check camera index `0`, Windows camera access, and whether another application is using the camera. The original application exits when capture returns an empty frame. |
| ROI selects another region | Keep other motion out of the frame and press `r` before moving the hand again. |

## Preserved implementation

`src/Term_Project.cpp` is a byte-for-byte copy of the final project source. The organization work changes the solution, project configuration, documentation, and asset locations. It does not change detection thresholds or algorithm behavior.

See [validation status](validation.md) for the source checksum and the checks performed.
