#include <windows.h>
#include <imm.h>
#include <shellapi.h>

#include <cwchar>
#include <string>

namespace {
const WCHAR kImeFileName[] = L"mzimeko.ime";
const WCHAR kKeyboardLayoutsKey[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Keyboard Layouts";
const WCHAR kImeSubdirectory[] =
#ifdef _WIN64
    L"x64\\";
#else
    L"x86\\";
#endif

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
    MessageBoxW(NULL, message.c_str(), L"MZ-IME Korean Input Setup",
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
    if (!success && error == ERROR_INVALID_PARAMETER) {
        union {
            DWORD alignment;
            BYTE bytes[SECURITY_MAX_SID_SIZE];
        } administratorsSid;
        DWORD sidSize = sizeof(administratorsSid.bytes);
        if (!CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL,
                                administratorsSid.bytes, &sidSize)) {
            error = GetLastError();
            return false;
        }
        BOOL isMember = FALSE;
        if (!CheckTokenMembership(NULL, administratorsSid.bytes, &isMember)) {
            error = GetLastError();
            return false;
        }
        elevated = isMember != FALSE;
        error = ERROR_SUCCESS;
        return true;
    }
    if (!success)
        return false;
    elevated = elevation.TokenIsElevated != 0;
    return true;
}

bool GetModuleDirectory(std::wstring& directory)
{
    WCHAR modulePath[MAX_PATH] = {0};
    const DWORD length = GetModuleFileNameW(NULL, modulePath, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        ShowError(L"Finding the setup program", GetLastError());
        return false;
    }

    WCHAR* separator = std::wcsrchr(modulePath, L'\\');
    if (!separator) {
        ShowError(L"Finding the setup program", ERROR_INVALID_NAME);
        return false;
    }
    directory.assign(modulePath, separator + 1);
    return true;
}

bool GetImePath(bool wow64, std::wstring& path)
{
    WCHAR systemDirectory[MAX_PATH] = {0};
    UINT length = 0;
#ifdef _WIN64
    if (wow64) {
        length = GetSystemWow64DirectoryW(
            systemDirectory, static_cast<UINT>(
                sizeof(systemDirectory) / sizeof(systemDirectory[0])));
    } else
#else
    (void)wow64;
#endif
    {
        length = GetSystemDirectoryW(
            systemDirectory, static_cast<UINT>(
                sizeof(systemDirectory) / sizeof(systemDirectory[0])));
    }

    if (length == 0 || length >=
            sizeof(systemDirectory) / sizeof(systemDirectory[0])) {
        ShowError(L"Finding the Windows system directory", GetLastError());
        return false;
    }
    path.assign(systemDirectory);
    path.append(L"\\");
    path.append(kImeFileName);
    return true;
}

bool CopyImeFile(bool wow64)
{
    std::wstring sourcePath;
    if (!GetModuleDirectory(sourcePath))
        return false;
    sourcePath.append(wow64 ? L"x86\\" : kImeSubdirectory);
    sourcePath.append(kImeFileName);

    std::wstring destinationPath;
    if (!GetImePath(wow64, destinationPath))
        return false;
    if (!CopyFileW(sourcePath.c_str(), destinationPath.c_str(), FALSE)) {
        ShowError(L"Copying the IME file", GetLastError());
        return false;
    }
    return true;
}

REGSAM GetRegistryView()
{
#ifdef _WIN64
    return KEY_WOW64_64KEY;
#else
    return KEY_WOW64_32KEY;
#endif
}

HKL FindRegisteredIme()
{
    HKEY layouts = NULL;
    const REGSAM access = KEY_ENUMERATE_SUB_KEYS | KEY_QUERY_VALUE;
    LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, kKeyboardLayoutsKey, 0,
                                access | GetRegistryView(), &layouts);
    if (result != ERROR_SUCCESS)
        result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, kKeyboardLayoutsKey, 0,
                               access, &layouts);
    if (result != ERROR_SUCCESS)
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

bool RegisterIme(bool wow64)
{
    if (FindRegisteredIme())
        return true;

    std::wstring imePath;
    if (!GetImePath(wow64, imePath))
        return false;
    if (!ImmInstallIMEW(imePath.c_str(), L"MZ-IME Korean Input")) {
        ShowError(L"Registering MZ-IME Korean Input with Windows", GetLastError());
        return false;
    }
    return true;
}

bool RegisterWow64Ime()
{
    std::wstring setupPath;
    if (!GetModuleDirectory(setupPath))
        return false;
    setupPath.append(L"ime_setup32.exe");
    SHELLEXECUTEINFOW executeInfo = {0};
    executeInfo.cbSize = sizeof(executeInfo);
    executeInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
    executeInfo.lpFile = setupPath.c_str();
    executeInfo.lpParameters = L"/i-wow64";
    executeInfo.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&executeInfo)) {
        ShowError(L"Registering the 32-bit IME", GetLastError());
        return false;
    }
    const DWORD waitResult = WaitForSingleObject(executeInfo.hProcess, INFINITE);
    DWORD exitCode = 0;
    BOOL gotExitCode = FALSE;
    DWORD error = ERROR_INSTALL_FAILURE;
    if (waitResult == WAIT_OBJECT_0) {
        gotExitCode = GetExitCodeProcess(executeInfo.hProcess, &exitCode);
        if (!gotExitCode)
            error = GetLastError();
    } else {
        error = GetLastError();
    }
    CloseHandle(executeInfo.hProcess);
    if (!gotExitCode || exitCode != 0) {
        ShowError(L"Registering the 32-bit IME", error);
        return false;
    }
    return true;
}

bool InstallIme(bool wow64Registration)
{
    if (!wow64Registration) {
        if (!CopyImeFile(false))
            return false;
#ifdef _WIN64
        if (!CopyImeFile(true))
            return false;
#endif
    }

    if (!RegisterIme(wow64Registration))
        return false;

#ifdef _WIN64
    if (!wow64Registration && !RegisterWow64Ime())
        return false;
#endif

    if (!wow64Registration) {
        MessageBoxW(NULL,
                    L"MZ-IME Korean Input is installed. Add it from Windows language "
                    L"settings under Korean keyboards.",
                    L"MZ-IME Korean Input Setup", MB_OK | MB_ICONINFORMATION);
    }
    return true;
}
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR commandLine, int)
{
    const bool wow64Registration =
        lstrcmpiA(commandLine, "/i-wow64") == 0;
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
        executeInfo.lpParameters = wow64Registration ? L"/i-wow64" : NULL;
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

    if (wow64Registration)
        return InstallIme(true) ? 0 : 1;
    return InstallIme(false) ? 0 : 1;
}
