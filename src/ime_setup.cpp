#include <windows.h>
#include <imm.h>
#include <shellapi.h>

#include <cwchar>
#include <string>

namespace {
const WCHAR kImeFileName[] = L"mzimeko.ime";
const WCHAR kKeyboardLayoutsKey[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Keyboard Layouts";

void ShowError(const WCHAR* action, DWORD error)
{
    WCHAR detail[256] = {0};
    WCHAR errorCode[32] = {0};
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM |
                       FORMAT_MESSAGE_IGNORE_INSERTS,
                   NULL, error, 0, detail,
                   static_cast<DWORD>(sizeof(detail) / sizeof(detail[0])),
                   NULL);
    wsprintfW(errorCode, L"%lu", error);
    std::wstring message(action);
    message.append(L" failed (error ");
    message.append(errorCode);
    message.append(L").\n");
    message.append(detail);
    MessageBoxW(NULL, message.c_str(), L"MZ-IMEKO Setup",
                MB_OK | MB_ICONERROR);
}

bool IsElevated(bool& elevated, DWORD& error)
{
    HANDLE token = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        error = GetLastError();
        return false;
    }

    TOKEN_ELEVATION elevation = {0};
    DWORD size = 0;
    const BOOL success = GetTokenInformation(
        token, TokenElevation, &elevation, sizeof(elevation), &size);
    if (!success)
        error = GetLastError();
    CloseHandle(token);
    if (!success)
        return false;
    elevated = elevation.TokenIsElevated != 0;
    return true;
}

HKL FindRegisteredIme()
{
    HKEY layouts = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kKeyboardLayoutsKey, 0,
                      KEY_ENUMERATE_SUB_KEYS | KEY_QUERY_VALUE,
                      &layouts) != ERROR_SUCCESS)
        return NULL;

    HKL ime = NULL;
    for (DWORD index = 0; ; ++index) {
        WCHAR layoutId[32] = {0};
        DWORD length = sizeof(layoutId) / sizeof(layoutId[0]);
        const LONG enumResult = RegEnumKeyExW(
            layouts, index, layoutId, &length, NULL, NULL, NULL, NULL);
        if (enumResult != ERROR_SUCCESS)
            break;

        HKEY layout = NULL;
        if (RegOpenKeyExW(layouts, layoutId, 0, KEY_QUERY_VALUE,
                          &layout) != ERROR_SUCCESS)
            continue;

        WCHAR imeFile[64] = {0};
        DWORD bytes = sizeof(imeFile);
        const LONG queryResult = RegQueryValueExW(
            layout, L"IME File", NULL, NULL,
            reinterpret_cast<BYTE*>(imeFile), &bytes);
        RegCloseKey(layout);
        if (queryResult == ERROR_SUCCESS &&
            lstrcmpiW(imeFile, kImeFileName) == 0) {
            ime = reinterpret_cast<HKL>(
                static_cast<ULONG_PTR>(std::wcstoul(layoutId, NULL, 16)));
            break;
        }
    }

    RegCloseKey(layouts);
    return ime;
}

bool RegisterIme(const std::wstring& imePath)
{
    if (FindRegisteredIme())
        return true;

    if (!ImmInstallIMEW(imePath.c_str(), L"MZ-IMEKO Korean")) {
        ShowError(L"Registering MZ-IMEKO with Windows", GetLastError());
        return false;
    }
    return true;
}

bool GetSiblingImePath(std::wstring& path)
{
    WCHAR modulePath[MAX_PATH] = {0};
    const DWORD length = GetModuleFileNameW(
        NULL, modulePath, static_cast<DWORD>(
            sizeof(modulePath) / sizeof(modulePath[0])));
    if (length == 0 || length >= sizeof(modulePath) / sizeof(modulePath[0])) {
        ShowError(L"Finding the setup program", GetLastError());
        return false;
    }

    WCHAR* separator = std::wcsrchr(modulePath, L'\\');
    if (!separator) {
        ShowError(L"Finding the setup program", ERROR_INVALID_NAME);
        return false;
    }
    path.assign(modulePath, separator + 1);
    path.append(kImeFileName);
    return true;
}

bool InstallIme()
{
    std::wstring sourcePath;
    if (!GetSiblingImePath(sourcePath))
        return false;

    WCHAR systemDirectory[MAX_PATH] = {0};
    const UINT length = GetSystemDirectoryW(
        systemDirectory, static_cast<UINT>(
            sizeof(systemDirectory) / sizeof(systemDirectory[0])));
    if (length == 0 || length >=
            sizeof(systemDirectory) / sizeof(systemDirectory[0])) {
        ShowError(L"Finding the Windows system directory", GetLastError());
        return false;
    }

    std::wstring destinationPath(systemDirectory);
    destinationPath.append(L"\\");
    destinationPath.append(kImeFileName);
    if (!CopyFileW(sourcePath.c_str(), destinationPath.c_str(), FALSE)) {
        ShowError(L"Copying the IME file", GetLastError());
        return false;
    }

    if (!RegisterIme(destinationPath))
        return false;

    MessageBoxW(NULL,
                L"MZ-IMEKO is installed. Add it from Windows language "
                L"settings under Korean keyboards.",
                L"MZ-IMEKO Setup", MB_OK | MB_ICONINFORMATION);
    return true;
}
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    bool elevated = false;
    DWORD error = ERROR_SUCCESS;
    if (!IsElevated(elevated, error)) {
        ShowError(L"Checking administrator permissions", error);
        return 1;
    }

    if (!elevated) {
        WCHAR modulePath[MAX_PATH] = {0};
        const DWORD length = GetModuleFileNameW(
            NULL, modulePath, static_cast<DWORD>(
                sizeof(modulePath) / sizeof(modulePath[0])));
        if (length == 0 || length >=
                sizeof(modulePath) / sizeof(modulePath[0])) {
            ShowError(L"Finding the setup program", GetLastError());
            return 1;
        }

        SHELLEXECUTEINFOW executeInfo = {0};
        executeInfo.cbSize = sizeof(executeInfo);
        executeInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
        executeInfo.lpVerb = L"runas";
        executeInfo.lpFile = modulePath;
        executeInfo.nShow = SW_SHOWNORMAL;
        if (!ShellExecuteExW(&executeInfo)) {
            const DWORD error = GetLastError();
            if (error != ERROR_CANCELLED)
                ShowError(L"Requesting administrator permissions", error);
            return error == ERROR_CANCELLED ? 0 : 1;
        }
        if (executeInfo.hProcess)
            CloseHandle(executeInfo.hProcess);
        return 0;
    }

    return InstallIme() ? 0 : 1;
}
