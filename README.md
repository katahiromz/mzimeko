# mzimeko
MZ-IME Korean Input

`mzimeko` is a Windows IMM32 input method using the standard Korean 두벌식
(2-beolsik) keyboard. It composes Hangul syllables inline, supports backspace
and escape while composing, and commits the composition with Space or Enter.
The `VK_HANGUL` key toggles between Hangul and Latin input while the IME remains
open; on 101-key keyboards, Right Alt does the same. Pressing either key while
the IME is closed opens it in Hangul mode. Right Ctrl opens Hanja candidates
while composing, as an alternative to `VK_HANJA`. Closing the IME leaves normal
keyboard input to the application.

While a supported Hangul word is being composed, press `VK_HANJA` to open its
Hanja candidates. Use Up/Down or the displayed number keys to choose a
candidate, then press Enter or Space to commit it; Escape closes the list and
keeps the Hangul composition. The built-in dictionary currently contains a
small set of common words, including 한국 (韓國), 학교 (學校), and 대한민국
(大韓民國); unmatched words remain available as Hangul without conversion.
Dictionary terms can also be converted within a longer composition, with the
surrounding Hangul preserved in the candidate.

The project requires a C++03-compatible compiler. The Hangul composer is
independent of Windows and can be tested on any platform:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

On Windows, build for both architectures to create 32-bit and 64-bit IMEs:

```powershell
cmake -S . -B build32 -A Win32
cmake --build build32 --config Release
cmake -S . -B build64 -A x64
cmake --build build64 --config Release
```

For a combined installation, place the 32-bit `mzimeko.ime` in `x86`,
the 64-bit `mzimeko.ime` in `x64`, and `ime_setup32.exe` plus
`ime_setup64.exe` together in the same directory. Run `ime_setup64.exe` on
64-bit Windows. It installs the native 64-bit IME in System32 and the 32-bit
IME in SysWOW64, then registers each with the matching Windows architecture.
On 32-bit Windows, run `ime_setup32.exe` with the 32-bit IME in `x86`.
After installation, add MZ-IMEKO from Korean keyboard options in Windows
language settings.
