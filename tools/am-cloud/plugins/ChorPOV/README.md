# ChorPOV 0.1 • source preview

A single-frame POV-Ray handoff for Animation:Master 19.5 x64 on Windows.
The portable scene writer passed fixture tests. The MFC host module has yet to be compiled or loaded. POV-Ray has not parsed the generated files here.

## Build and install

1. Use Visual Studio 2022 with v143 Desktop C++, MFC for x64, and a Windows SDK. Extract sdk195.zip. Keep the SDK separate from this folder.
2. From a VS 2022 Developer Command Prompt in this folder, run the command below, substituting the directory containing Include and Lib.
3. With A:M closed, copy Release/ChorPOV_64.hxt beside your other installed .hxt plugins. Restart A:M. Remove that file with A:M closed to uninstall.

    build.cmd "F:\SDK\V19_5"

## Render

Save your project first. Open the Choreography, set the time and right-click the Choreography itself. If the view targets a model, use the Choreography entry in Project Workspace. The plugin registers two HOT_CHOR commands.

- Wizards → Render with POV-Ray… asks for the installed POV-Ray for Windows executable (typically pvengine64.exe). Use only your trusted installation. Then enter a new folder name in the Save dialog, for example Shot01. The name denotes a directory, without an extension.
- Export → POV-Ray Scene… creates the same files without launching anything.

Use a short writable path. Every render needs a fresh directory. frame.pov contains the editable geometry, camera and lighting. frame.ini requests a 1280 × 720 antialiased PNG. POV-Ray runs separately and reports progress and errors in its own window. The plugin does not wait for completion or import frame.png. For manual rendering, run from the output directory with frame.ini as the input. Check POV-Ray file permissions if the output is blocked. An interrupted export may leave frame.part.

## Verify before production use

1. Render smoke.pov directly in POV-Ray at 16:9. Expect a red square against dark gray. This fixture exercises the writer independently of A:M.
2. Test a copy of a simple scene with one perspective camera, a point light, a red object on the left and a blue one on the right. Compare the Export command's frame.pov against A:M. Check horizontal orientation, camera roll, and coverage. The camera assumes local +Z forward, +Y up and a 35 mm horizontal gate. If geometry is behind the camera, try negating the direction vector in the exported file to diagnose the convention.
3. Move one object on a later frame, hide another, and render to a second folder. Verify the pose, visibility and unchanged playhead. Check PNG creation in a folder containing spaces.
4. Try a small village subset before the full Choreography. Fixed ST_16 subdivision can be expensive. Mesh extraction and writing run on A:M's UI thread. Only rendering runs externally.

## Scope

Uses the first active camera in SDK traversal order. No viewport camera selection or orthographic matching. All active lights are approximated as point sources, with a camera light if none exist. Diffuse RGB, transparency and specular strength are approximations. Invalid normal indices switch the whole mesh to flat shading. Only geometry supplied by HChor::BuildExportModel is included. No decal or procedural shader translation, hair, particles, volumetrics, sequence queue or native render integration.

The build project follows the Setbiaser 19.5 x64 configuration. To repeat the portable test with GCC, run g++ -std=c++20 test.cpp -o test and then ./test. The output should match smoke.pov. This test uses synthetic SDK-shaped data.
