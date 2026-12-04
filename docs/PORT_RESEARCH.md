# PlayerPRO 2026 — Port research (2026-12-04)

## Mission
Preserve the original tracker, its musical workflow, native MADK format and DSP; make a portable native Windows 10/11 x64 editor available to new users. Interoperate with OpenMPT and Renoise without replacing the original engine.

## Historical context
Antoine Rosset released PlayerPRO code into the public domain (upstream LICENSE.txt). Preserve attribution to Rosset, Charles W. Betts and all contributors; audit third-party files individually before distribution.
- https://github.com/MaddTheSane/PlayerPRO/blob/master/LICENSE.txt
- https://www.factmag.com/2017/07/24/aphex-twin-vordhosbn-behind-the-scenes-video/
- https://forum.renoise.com/t/anyone-who-likes-aphex-twin-and-trackers/47971
The 2017 Vordhosbn video documents Aphex Twin's use of PlayerPRO. Reports of his granular/FFT contributions are leads, not proof that those exact plugins are in the public source. No endorsement implied.

## Existing code and alternative branches
- https://github.com/MaddTheSane/PlayerPRO — PlayerPROCore C engine, WaveOut and Windows plugin loader; Cocoa editor is not a Windows application.
- https://sourceforge.net/p/playerpro/gitcode/ci/SDLAudio/tree/ — older experimental audio branch; compare implementation before reuse.
- https://sourceforge.net/p/playerpro/gitcode/ci/PP5-CPlusPlusRewrite/tree/ — older C++ rewrite branch, still includes Xcode project; evaluate editor logic.
- https://sourceforge.net/p/playerpro/gitcode/forks/ — branches including PlayerPRO5 and Classic; mindform fork also listed.
- https://github.com/findsp/PlayerPRO — parallel Linux port effort; profile lists intended goals, not verified completed port. Compare commits and contact maintainers if useful.
- https://sourceforge.net/projects/playerpro/files/PlayerPRO%205.x/PlayerPro%205.10/ — 5.x source archive as historical UI/feature reference.

## Candidate dependencies and reference projects
- https://github.com/gnustep/tools-windows-msvc — native Objective-C runtime, Foundation and optional AppKit on Windows; evaluate a real PlayerPRO view before committing to this approach.
- https://github.com/gnustep/apps-gorm — interface archive/editor tooling; no guarantee of full XIB compatibility.
- https://github.com/libsdl-org/SDL — portable audio backend alternative; preserve original mixer.
- https://github.com/OpenMPT/openmpt — libopenmpt for independent playback comparisons and format reference; not a full editor/export API.
- https://github.com/milkytracker/MilkyTracker — keyboard, pattern and sample editing reference.
- https://github.com/schismtracker/schismtracker — IT editing and cross-platform implementation reference.
- https://github.com/fstarred/xrns2xmod and https://www.renoise.com/tools/xrns2xmod — Renoise to XM/MOD conversion precedent.
- https://forum.renoise.com/t/is-there-a-way-i-could-get-a-copy-of-the-file-formats-xrns-xrni/48894/2 — ZIP/XML structure; Renoise ships XML schemas.

## Implementation priorities
1. Build original core and format plugins on Windows x64, verify audio and MADK round-trip.
2. Compare old and new editor code, inventory DSP and editor features, probe GNUstep; if blocked, adapt a native GUI preserving original workflow.
3. Test XM/MOD import/export and IT import against independent trackers; add loss reporting.
4. Native XRNS/XRNI exchange later; preserve original project and report unsupported DSP and instruments.
5. Package portable releases only after tests; preserve original master. Do not assume forks, branches or dependencies compile without verification. Audit third-party licenses before copying implementation code.

Current status: research only; no verified complete Windows GUI port found; no external source integrated by this note.
