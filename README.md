# mzimeko
MZ-IME Korean Input

`mzimeko` is a Windows IMM32 input method with selectable Korean 두벌식
(2-beolsik), 세벌식 390, and 세벌식 Final keyboard layouts. It composes Hangul
syllables inline, supports backspace and escape while composing, and commits the
composition with Space or Enter.
The `VK_HANGUL` key toggles between Hangul and Latin input while the IME remains
open; on 101-key keyboards, Right Alt does the same. Pressing either key while
the IME is closed opens it in Hangul mode. Right Ctrl opens Hanja candidates
while composing, as an alternative to `VK_HANJA`. Closing the IME leaves normal
keyboard input to the application.
On a Japanese keyboard, the unmodified half-width/full-width key also opens
and closes MZ-IME Korean when its Korean keyboard layout is selected.

While a supported Hangul word is being composed, press `VK_HANJA` to open its
Hanja candidates. Use Up/Down or the displayed number keys to choose a
candidate; Page Up/Down moves between candidate pages. Press Enter or Space to
commit the selected candidate; Escape closes the list and keeps the Hangul
composition. Number keys select a candidate on the current page. The built-in
dictionary includes common terms such as 한국 (韓國), 학교 (學校), 질문 (質問),
and 대한민국 (大韓民國); unmatched words remain available as Hangul without
conversion.
Dictionary terms can also be converted within a longer composition, with the
surrounding Hangul preserved in the candidate.

## Implementation status

| Feature | Status |
| --- | --- |
| Windows IMM32 IME, 32-bit and 64-bit builds | Implemented |
| Korean 2-beolsik, 3-beolsik 390, and 3-beolsik Final composition | Implemented |
| Inline composition, backspace, Escape cancel, Space/Enter commit | Implemented |
| Hangul/Latin mode toggle (`VK_HANGUL`, Right Alt) | Implemented |
| Hanja candidate list, arrow/page navigation, number selection, and built-in common-word dictionary | Implemented; dictionary is limited |
| Full-width alphanumeric input | Not implemented |
| User dictionary registration, removal, enumeration, and Hanja conversion via IMM32 | Implemented |
| User dictionary editor | Implemented through the IME configuration dialog |

Select the keyboard layout in the MZ-IME Korean configuration dialog, available
from Windows' Korean keyboard options. The same dialog lets you add, update, or
remove user dictionary entries. User dictionary entries are stored per Windows user under
`HKCU\Software\Katayama Hirofumi MZ\mzimeko\Dictionary`. Applications can
manage them through the standard IMM32 `ImeRegisterWord`, `ImeUnregisterWord`, and
`ImeEnumRegisterWord` APIs (style `0`).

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

MSVC builds statically link the Visual C++ runtime, so the setup executables
do not require a separate runtime installation.

For a combined installation, place the 32-bit `mzimeko.ime` in `x86`,
the 64-bit `mzimeko.ime` in `x64`, and `ime_setup32.exe` plus
`ime_setup64.exe` together in the same directory. Run `ime_setup64.exe` on
64-bit Windows. It installs the native 64-bit IME in System32 and the 32-bit
IME in SysWOW64, then registers each with the matching Windows architecture.
On 32-bit Windows, run `ime_setup32.exe` with the 32-bit IME in `x86`.
Setup requires administrator privileges and requests elevation when needed.
After installation, add MZ-IME Korean from Korean keyboard options in Windows
language settings and select it using the Windows input language selector
(for example, Windows+Space). The half-width/full-width key toggles the
selected IME; it does not switch from the Japanese input language to Korean.
