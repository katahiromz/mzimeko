#include <windows.h>
#include <imm.h>
#include <shellapi.h>

namespace {
DWORD openError = ERROR_SUCCESS;
DWORD elevationError = ERROR_SUCCESS;
DWORD sidError = ERROR_SUCCESS;
DWORD membershipError = ERROR_SUCCESS;
BOOL tokenElevated = FALSE;
BOOL administratorMember = FALSE;
int closedTokens = 0;
int membershipChecks = 0;

BOOL WINAPI TestOpenProcessToken(HANDLE, DWORD, PHANDLE token)
{
    if (openError != ERROR_SUCCESS) {
        SetLastError(openError);
        return FALSE;
    }
    *token = reinterpret_cast<HANDLE>(1);
    return TRUE;
}

BOOL WINAPI TestGetTokenInformation(HANDLE, TOKEN_INFORMATION_CLASS,
                                    LPVOID information, DWORD, PDWORD)
{
    if (elevationError != ERROR_SUCCESS) {
        SetLastError(elevationError);
        return FALSE;
    }
    static_cast<TOKEN_ELEVATION*>(information)->TokenIsElevated = tokenElevated;
    return TRUE;
}

BOOL WINAPI TestCloseHandle(HANDLE)
{
    ++closedTokens;
    return TRUE;
}

BOOL WINAPI TestCreateWellKnownSid(WELL_KNOWN_SID_TYPE type, PSID, PSID,
                                  DWORD*)
{
    if (type != WinBuiltinAdministratorsSid) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (sidError != ERROR_SUCCESS) {
        SetLastError(sidError);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI TestCheckTokenMembership(HANDLE token, PSID, PBOOL member)
{
    ++membershipChecks;
    if (token != NULL || membershipError != ERROR_SUCCESS) {
        SetLastError(membershipError != ERROR_SUCCESS ? membershipError :
                     ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *member = administratorMember;
    return TRUE;
}
}

#define OpenProcessToken TestOpenProcessToken
#define GetTokenInformation TestGetTokenInformation
#define CloseHandle TestCloseHandle
#define CreateWellKnownSid TestCreateWellKnownSid
#define CheckTokenMembership TestCheckTokenMembership
#include "../src/ime_setup.cpp"
#undef OpenProcessToken
#undef GetTokenInformation
#undef CloseHandle
#undef CreateWellKnownSid
#undef CheckTokenMembership

int main()
{
    bool elevated = false;
    DWORD error = ERROR_SUCCESS;
    tokenElevated = TRUE;
    if (!IsElevated(elevated, error) || !elevated || closedTokens != 1 ||
        membershipChecks != 0)
        return 1;

    elevationError = ERROR_INVALID_PARAMETER;
    administratorMember = TRUE;
    if (!IsElevated(elevated, error) || !elevated || error != ERROR_SUCCESS ||
        membershipChecks != 1)
        return 2;
    administratorMember = FALSE;
    if (!IsElevated(elevated, error) || elevated || error != ERROR_SUCCESS ||
        membershipChecks != 2)
        return 3;

    membershipError = ERROR_ACCESS_DENIED;
    if (IsElevated(elevated, error) || error != ERROR_ACCESS_DENIED)
        return 4;
    membershipError = ERROR_SUCCESS;
    sidError = ERROR_NOT_ENOUGH_MEMORY;
    if (IsElevated(elevated, error) || error != ERROR_NOT_ENOUGH_MEMORY ||
        membershipChecks != 3)
        return 5;
    sidError = ERROR_SUCCESS;
    elevationError = ERROR_ACCESS_DENIED;
    if (IsElevated(elevated, error) || error != ERROR_ACCESS_DENIED ||
        membershipChecks != 3)
        return 6;
    openError = ERROR_ACCESS_DENIED;
    if (IsElevated(elevated, error) || error != ERROR_ACCESS_DENIED ||
        closedTokens != 6)
        return 7;
    return 0;
}
