#include <windows.h>
#include <winver.h>

#include <cstdio>
#include <vector>

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2) {
        std::fprintf(stderr, "Expected the IME file path\n");
        return 1;
    }

    const DWORD size = GetFileVersionInfoSizeW(argv[1], NULL);
    if (!size) {
        std::fprintf(stderr, "IME version resource missing (error %lu)\n",
                     GetLastError());
        return 1;
    }

    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(argv[1], 0, size, &data[0])) {
        std::fprintf(stderr, "Cannot read IME version resource (error %lu)\n",
                     GetLastError());
        return 1;
    }

    VS_FIXEDFILEINFO* fixed = NULL;
    UINT length = 0;
    if (!VerQueryValueW(&data[0], L"\\", reinterpret_cast<void**>(&fixed),
                        &length) ||
        length < sizeof(*fixed) || fixed->dwSignature != VS_FFI_SIGNATURE ||
        fixed->dwFileType != VFT_DRV ||
        fixed->dwFileSubtype != VFT2_DRV_INPUTMETHOD) {
        std::fprintf(stderr, "IME driver version information is invalid\n");
        return 1;
    }

    WORD* translation = NULL;
    if (!VerQueryValueW(&data[0], L"\\VarFileInfo\\Translation",
                        reinterpret_cast<void**>(&translation), &length) ||
        length < 2 * sizeof(WORD) || translation[0] != 0x0412 ||
        translation[1] != 1200) {
        std::fprintf(stderr, "IME Korean translation is missing\n");
        return 1;
    }

    WCHAR* description = NULL;
    if (!VerQueryValueW(&data[0], L"\\StringFileInfo\\041204B0\\FileDescription",
                        reinterpret_cast<void**>(&description), &length) ||
        !length || !description[0]) {
        std::fprintf(stderr, "IME description is missing\n");
        return 1;
    }
    return 0;
}
