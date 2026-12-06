# Windows native editor — sample milestone

PlayerPRO 5.10 DP7 remains the functional reference (DP7-original branch). The portable C core is from 6.x. The new native Win32 editor is an adaptation, not a binary-compatible port of the complete Carbon UI.

## Verified baseline
GitHub Actions run 47440333103 passed Windows x64 build, plugin discovery, MOD import, note editing, MADK round-trip, new song, appended pattern, and WAV import/persistence.

## Sample editor
- WindowsEditor/SampleOps.h: original MAD sample structures; signed 8/16-bit PCM, frame-aligned byte loops; validate parameters before mutation.
- WindowsEditor/SampleEditor.h: modal native Win32 instrument/sample editor; select an existing sample in the current instrument; mono/stereo overview; sample and instrument names, rate, volume, loop start/end (exclusive), off/forward/ping-pong. Apply commits metadata; Close does not apply uncommitted fields. Song playback is stopped before entry.
- DP7 source reference: Files/wds_general/Samples.c and InstruList.c. These use byte-based loop start and length; the Windows UI exposes frame boundaries instead.
- IntegrationSmoke checks waveform decoding, invalid loop rejection, metadata editing and MADK persistence. Test added, result must be verified on CI before marking PASS.

Not yet implemented: sample audition, sample selection/zoom, destructive PCM filters, envelope editor, key mapping, adding additional samples into an existing instrument, waveform editing, original DP7 visual layout. Audio hardware playback is not established by these automated file tests. Original DMF plug-in remains excluded on Windows until its incomplete parser is reviewed.
