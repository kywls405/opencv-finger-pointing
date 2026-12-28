# Validation status

## Repository preparation

| Check | Result |
| --- | --- |
| Final C++ source against the original project | Exact byte match |
| Four reference BMP images against originals | Exact byte matches |
| Eighteen intermediate PNG captures against originals | Exact byte matches |
| Four presentation photos against embedded slide images | Exact byte matches |
| Visual Studio project, filters, and configuration example | Valid XML |
| Documentation links and relocated source references | Resolved successfully |
| Release x64 with OpenCV 3.4.5 | Build passed |
| Debug x64 with OpenCV 3.4.5 | Build passed |
| OpenCV runtime DLL copied for each configuration | Exact match to the installed dependency |
| Missing OpenCV dependency | Rejected with the expected configuration error |
| Git publication scope | 38 files; raw originals, binaries, and local settings excluded |

Both configurations were built with Visual Studio 2022 / MSVC v143 and the local OpenCV 3.4.5 x64 `vc15` distribution. The dependency check was also invoked with a nonexistent OpenCV path to confirm that an actionable error appears before compilation.

The SHA-256 checksum of `src/Term_Project.cpp` is:

```text
ac40e376ce269c4d51417d91fa4a49afef169ac7428499d205d08c80ff262c8f
```

The source has a `-text` Git attribute so its original line-ending bytes are preserved in the repository. Documentation and Visual Studio metadata use their own text attributes.

## Demonstration evidence

The final presentation provides qualitative examples of finger-axis estimation, pointing direction, and connected object-edge selection. Its photographs are reused in the README, with intermediate captures in the algorithm notes.

Camera capture and live hand detection were not rerun during repository preparation. Successful builds and preserved images do not establish runtime detection accuracy or performance. There is no labeled evaluation dataset, automated webcam regression, measured FPS result, or verified accuracy score in this repository.

## Remaining evaluation

- Measure detection and tip/base accuracy across left/right hands and palm/back views.
- Measure end-to-end frame rate on a specified camera resolution and CPU.
- Evaluate background contrast, lighting, clutter, and object-edge continuity.
- Measure how often ROI tracking requires reset and how temporal stabilization changes that rate.

These remain evaluation tasks rather than claimed project results.
