# PlayerPRO 5.10 DP7 — original editor baseline

Inspected the two original uploaded ZIPs. The source tree root is playerpro-gitcode-939bf717b42e2b2836e670e720c1596cd6b0de35; this identifies the archive, not a verified GitHub commit. Preserve original archives separately.

- App SHA256: 3ead4a0d7142a6b2cd0c4deb293741b06f0770ed365341d16ce1ac09f030b43d
- Source SHA256: 58e6905571ea602c254aee2dc3fc70d50a8b7f5d80288469f8ecae78df761f49
- 160 app files and 624 source files excluding ZIP metadata/directories.
- Source has 160 .c, 148 .h, 21 .cpp files.
- App executable is universal Mach-O, PPC and i386. Info.plist: OS X 10.4 PPC, 10.5 Intel.
- Build target Carbon, PPMacho.xcodeproj; not directly Windows-compatible. TODO.txt describes beta limitations including MIDI, scroll wheel, VST and Linux support.
- Editor files: Files/wds_editors/ClassicalP.c, Command.c, Editor.c, Mozart.c, StaffEditor.c, WaveEditor.c; Files/Pattern.c, Partition.c. Carbon/QuickDraw calls are intertwined with editor logic.
- Files/FFT-Dialog.c and FourierNEW.c are present; latter is a candidate for DSP extraction. No attribution to Aphex Twin or granular algorithm verified.
- Original sample filters include Amplitude, Backwards, Crop, CrossFade, Depth, Echo, Fade, Invert, Length, Mix, Normalize, Sampling Rate, Silence, Smooth, ToneGenerator. Digital pattern plugins include CompFade, FadeNote, FadeVol, NoteTrans, Propagate, Revert.
- Original Windows engine sources include Win-DirectSound.c, Win-WaveDriver.c, Win-FileUtils.c and Win-PlugImport.c under MADDriver.source/MADDriver.Source.
- UI resources: Carbon.r, General-rez.r, English.lproj/PPMenus.r, other Rez resources and app .rsrc/.icns assets.
- Original LICENSE.txt declares PlayerPRO public domain; third-party ASIO and VST SDK files need independent license review.

Decision: DP7 is the editor feature and UI baseline, 5.9.8 stable reference; use 6.x Windows core only where useful. First assess adapting editor logic and Carbon drawing/event calls to a native Windows UI; do not assume GNUstep solves Carbon. Preserve existing original branches. No source archive imported or editor compiled in this inspection.
