# ChorPOV 0.3 • A:M 19.5 x64

Close A:M and replace ChorPOV_64.hxt in the HXT folder. Keep any backup outside that folder. Restart and right-click a Choreography. Choose Wizards → Render with POV-Ray or Export → POV-Ray Scene. Export works without POV-Ray. Render uses the installed Windows pvengine64.exe. Browse once to set the default renderer for your Windows account. Selection saves immediately, even if you cancel the render. Browse again to replace it. If the file moves, select it again. Image settings remain session-only.

Version 0.3 corrects horizontal camera orientation for new stills and sequences. Re-export older scenes to apply this change.

- Current frame preserves the exact playhead time.
- All frames covers zero through the choreography's total time, inclusive, using project FPS. Step 1 includes every frame.
- Specific frames accepts 0, 5, 12-24 or a single number. Step 2 gives 0, 5, 12, 14, 16, 18, 20, 22, 24. Each range starts independently. Duplicates are removed and the result is sorted. Maximum 100000 selected frames.
- Choose a preset or type pixel dimensions. Quality controls POV-Ray shading. Patch detail changes the exported mesh. Start at 4 for heavy scenes. Transparent PNG makes the background transparent.

Enter a NEW folder name in the Save dialog. Each frame stores a complete mesh. Try three frames before a long sequence. Cancel stops preparation between frames, leaving partial files. A:M returns to the original time after export. Once POV-Ray starts, cancel in POV-Ray.

frame.ini is the render job. A single scene uses frame.pov and frame.png. For sequences frame.pov selects shot1.inc, shot2.inc and so on. PNG numbering starts at 1 regardless of A:M time. frames.csv maps sequence numbers to original A:M frames. Render the INI from its output folder so relative paths resolve. The plugin launches the renderer asynchronously.

The first active perspective camera is used. Lights are approximated as point sources. Basic diffuse color, specularity and transparency are included. Decals, procedural shaders and particles are unsupported. A frame with no active camera or no visible polygons stops export. Preview build, verify timing and materials on a saved test scene.

Build with VS 2022 v143 x64 MFC and build.cmd "F:\SDK\V19_5" from a Developer Command Prompt. Compile test.cpp separately with C++20 for portable tests.
