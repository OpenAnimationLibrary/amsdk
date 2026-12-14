# ChorPOV 0.5.1 • A:M 19.5 x64

Close A:M and replace ChorPOV_64.hxt in the HXT folder. Keep any backup outside that folder. Restart and right-click a Choreography. Choose Wizards → Render with POV-Ray or Export → POV-Ray Scene. Export works without POV-Ray. Render uses the installed Windows pvengine64.exe. Browse once to set the default renderer for your Windows account. Selection saves immediately, even if you cancel the render. Browse again to replace it. If the file moves, select it again. Image settings remain session-only.

Version 0.3 corrects horizontal camera orientation for new stills and sequences. Re-export older scenes to apply this change.

- Current frame preserves the exact playhead time.
- All frames covers zero through the choreography's total time, inclusive, using project FPS. Step 1 includes every frame.
- Specific frames accepts 0, 5, 12-24 or a single number. Step 2 gives 0, 5, 12, 14, 16, 18, 20, 22, 24. Each range starts independently. Duplicates are removed and the result is sorted. Maximum 100000 selected frames.
- Choose a preset or type pixel dimensions. Quality controls POV-Ray shading. Patch detail changes the exported mesh. Start at 4 for heavy scenes. Transparent PNG makes the background transparent.

The editable default output root is F:\povrayrenders. Each job creates a local YYYY-MM-DD_HH-MM-SS subfolder. A second job in the same second adds _2. An unavailable drive produces a prompt to change the folder. Custom roots last for this session. Each frame stores a complete mesh. Try three frames before a long sequence. Cancel stops preparation between frames, leaving partial files. A:M returns to the original time after export. Once POV-Ray starts, cancel in POV-Ray.

frame.ini is the render job. A single scene uses frame.pov and a timestamped PNG. For sequences frame.pov selects shot1.inc, shot2.inc and so on. PNG names use the folder timestamp followed by an underscore. Numbering starts at 1 regardless of A:M time. frames.csv maps sequence numbers to original A:M frames. Render the INI from its output folder so relative paths resolve. The plugin launches the renderer asynchronously.

The first active perspective camera is used. Lighting defaults to A:M scene lights. Each frame reads active lights, color, intensity, world position and camera global ambiance. No automatic fill is added in this mode. Bulb, sun and spot use point, parallel and spotlight sources. Direction uses local +Z. The cone uses half the factored ConeAngle with a fixed 80% inner cone, or 60 degrees full width if unavailable. Inspect the comments in the exported POV or INC file for type codes (0 bulb, 1 sun, 2 spot) and fallback notices. Unknown types use point lighting.

Choose Legacy point lights for the previous behavior including automatic fill when no lights are active. Camera light only ignores scene lamps. Intensity scales direct light from 0 to 1000%. Set ambient overrides the ambient finish from 0 to 100%. Scene shadows honors Cast Shadows in scene mode. Use Force shadows on/off to override. Select quality 9 for lighting comparisons.

The SDK property mapping and aim need verification in A:M. No distance attenuation matching, shadow map softness, per-object light linking or volumetrics. Disabling both diffuse and specular removes the light. Enabling only one approximates both. Particle systems and native procedural shader graphs are unsupported. A frame with no active camera or no visible polygons stops export. Preview build, verify timing and materials on a saved test scene.

## Diagnostic files

Each job now includes materials_N.txt for each A:M frame N, with the exported surface values, polygon coverage, map channels and texture assignments. Run unlit.ini in POV-Ray from the output directory to render colors with the same camera, UVs and transmission, without scene lights, highlights or reflections. A sequence uses the same frames as the regular job. The report is a snapshot of the SDK mesh export, not a listing of the full project material tree.

## Materials

Use the menu at the lower left. Bake color requests A:M model maps at up to 1024 (default), 2048 or 4096 pixels. Gradient colors depend on what the host bakes into the BMP. The first usable top-level color map per polygon supplies UV-mapped color. Missing maps fall back to surface values. Keep the maps folders with the scene. Each animated frame is baked separately.

Surface only skips baking. Both modes approximate specular intensity, highlight width, roughness, transparency, reflectivity, translucency and material ambiance. Highlight color is approximated by its peak strength. Transparency is straight transmission without glass refraction. Separate procedural maps for finish channels are not translated. Materials: legacy restores v0.4 shading.

Test one frame at quality 9 with a red-to-blue gradient, a glossy surface and a partially transparent patch in front of a checkerboard. Inspect the exported frame.pov or shotN.inc comment for mapped polygon counts. Check the BMP in maps_1 if a gradient is missing. Compare Surface only to isolate the effect of the color bake. Transparent PNG controls the background separately.

Build with VS 2022 v143 x64 MFC and build.cmd "F:\SDK\V19_5" from a Developer Command Prompt. Compile test.cpp separately with C++20 for portable tests.
