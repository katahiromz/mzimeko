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

On Windows, the same CMake project builds `mzimeko.ime` and `ime_setup.exe`.
Run `ime_setup.exe` to install the IME; it requests administrator permission,
copies the IME to the Windows system directory, and registers it with Windows
for Korean.
After installation, add MZ-IMEKO from Korean keyboard options in Windows
language settings.
