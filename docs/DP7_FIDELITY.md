# PlayerPRO 5.10 DP7 fidelity contract

The goal is to port PlayerPRO 5, not design a different tracker inspired by it. Preserve the original program's window roles, commands, terminology, editing behavior, icons, data model and DSP. Windows-native controls and temporary adapters are implementation details; do not treat their current layout as the product design. Avoid adding new product features unless requested or required by Windows compatibility.

## Original resources inspected
From the uploaded 5.10 DP7 source ZIP (revision 939bf717b42e2b2836e670e720c1596cd6b0de35, preserved on DP7-original):
- Files/English.lproj/PPMenus.r: original menu order File, Edit, Views, Editor, Instruments, Patterns, Internet, Help (preceded by Apple menu on Mac). Editor: Digital Editor, Box Editor, Classic Editor, Wave Preview. Patterns: Partition List, Patterns List, Create new pattern. Instruments: Instruments List, New..., Export As..., Delete.
- Files/English.lproj/Language-rez.r: DLOG 139 / DITL 139, digital editor, title "Pattern: 000", initial rectangle {44,6,440,1055}; 40 dialog items. Toolbar first row y=2..22, second row y=26..42, track header y=43..56, grid begins at x=21,y=56.
- DLOG 137 / DITL 202: Samples, initial rectangle {94,40,246,576}; 40 items, compact controls above waveform, which begins y=56 in English resources. Labels include Do Filters:, Zoom:, Size:, Selection:, Loop:, Amp:, Display:, Rate (c4spd):, Real Note:, X/Y Position:, Sample:. Do not confuse DITL 137 (file save dialog) with sample editor DITL 202.
- DLOG 140 / DITL 684: Instruments List, initial rectangle {117,192,399,605}; 32 items; list on left, instrument/sample metadata on right (Instrument, No samples, Size, Loop Start/Size, Volume, Rate, Real Note, Bits, Mode). The current Windows combined sample inspector is temporary; restore these separate original roles.
- Files/wds_editors/Editor.c: QuickDraw TextFont(4), TextSize(9) for digital editor text; original gray values 0xBBBB, 0xAAAA, 0x8888, 0x7777; RGB green (0x9999,0xFFFF,0x9999), cyan (0x6666,0xFFFF,0xFFFF), red (0xFFFF,0x3333,0x9999). Yellow from preferences. Use each color in its actual source context, not as an arbitrary theme. Font 4 is the classic Monaco font ID; use a metric-compatible substitute if original font is unavailable, do not distribute proprietary fonts.
- Files/wds_general/Samples.c: actual sample editing window. Files/wds_editors/WaveEditor.c is instead the musical Wave Preview editor (pattern/channel visualization). Keep these distinct.
- Files/wds_general/InstruList.c: original instrument list.
- Files/General-rez.r and Files/Carbon.r contain further original resources; inspect before reconstructing their graphics. Preserve icon assets from original where licensing permits.

## Implementation direction
Use the original resources as acceptance criteria while continuing feature recovery; no standalone redesign project. Keep the working Windows core and tested data operations; replace provisional UI with source-backed native adapters progressively. Original code remains unchanged on DP7-original. Do not claim visual fidelity until comparison with a running original or reliable screenshot. Current sample inspector and digital editor are not yet visually faithful. Automated build/data tests are not visual or audio playback tests.
