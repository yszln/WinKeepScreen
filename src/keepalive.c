#include "keepalive.h"
#include <stdlib.h>

static LPCWSTR REG_SETTINGS_PATH = L"Software\\KeepScreen";
static LPCWSTR REG_INTERVAL_VALUE = L"IntervalMinutes";

static volatile BOOL g_sessionLocked = FALSE;
static BOOL g_paused = FALSE;
static DWORD g_intervalMinutes = KEEPALIVE_DEFAULT_INTERVAL_MIN;
static DWORD g_nudgeCount = 0;
static BOOL g_hasNudged = FALSE;
static SYSTEMTIME g_lastNudgeTime;

static DWORD LoadIntervalFromRegistry(void) {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_SETTINGS_PATH, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return KEEPALIVE_DEFAULT_INTERVAL_MIN;
    }

    DWORD val = 0;
    DWORD size = sizeof(val);
    DWORD type = 0;
    LONG res = RegQueryValueExW(hKey, REG_INTERVAL_VALUE, NULL, &type, (LPBYTE)&val, &size);
    RegCloseKey(hKey);

    if (res == ERROR_SUCCESS && type == REG_DWORD &&
        val >= KEEPALIVE_MIN_INTERVAL_MIN && val <= KEEPALIVE_MAX_INTERVAL_MIN) {
        return val;
    }
    return KEEPALIVE_DEFAULT_INTERVAL_MIN;
}

static BOOL SaveIntervalToRegistry(DWORD minutes) {
    HKEY hKey = NULL;
    LONG res = RegCreateKeyExW(HKEY_CURRENT_USER, REG_SETTINGS_PATH, 0, NULL,
                               REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL);
    if (res != ERROR_SUCCESS) {
        return FALSE;
    }
    res = RegSetValueExW(hKey, REG_INTERVAL_VALUE, 0, REG_DWORD,
                         (const BYTE *)&minutes, sizeof(minutes));
    RegCloseKey(hKey);
    return (res == ERROR_SUCCESS);
}

void KeepAlive_Init(void) {
    srand((unsigned int)(GetTickCount() ^ GetCurrentProcessId()));
    g_sessionLocked = FALSE;
    g_paused = FALSE;
    g_intervalMinutes = LoadIntervalFromRegistry();
    g_nudgeCount = 0;
    g_hasNudged = FALSE;
    ZeroMemory(&g_lastNudgeTime, sizeof(g_lastNudgeTime));
}

void KeepAlive_SetSessionLocked(BOOL locked) {
    g_sessionLocked = locked;
}

BOOL KeepAlive_IsScreenLocked(void) {
    if (g_sessionLocked) {
        return TRUE;
    }

    /* Defense-in-depth: verify the active input desktop is the user's Default desktop. */
    HDESK hDesk = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
    if (hDesk == NULL) {
        /* When locked (Winlogon desktop) or UAC prompt is active, access is denied. */
        return TRUE;
    }

    WCHAR deskName[64] = {0};
    BOOL isDefault = FALSE;
    if (GetUserObjectInformationW(hDesk, UOI_NAME, deskName, sizeof(deskName), NULL)) {
        if (_wcsicmp(deskName, L"Default") == 0) {
            isDefault = TRUE;
        }
    }
    CloseDesktop(hDesk);

    return !isDefault;
}

void KeepAlive_SetPaused(BOOL paused) {
    g_paused = paused;
}

BOOL KeepAlive_IsPaused(void) {
    return g_paused;
}

DWORD KeepAlive_GetIntervalMinutes(void) {
    return g_intervalMinutes;
}

DWORD KeepAlive_GetIntervalMs(void) {
    return g_intervalMinutes * 60U * 1000U;
}

BOOL KeepAlive_SetIntervalMinutes(DWORD minutes) {
    if (minutes < KEEPALIVE_MIN_INTERVAL_MIN || minutes > KEEPALIVE_MAX_INTERVAL_MIN) {
        return FALSE;
    }
    g_intervalMinutes = minutes;
    SaveIntervalToRegistry(minutes);
    return TRUE;
}

DWORD KeepAlive_GetIdleTimeMs(void) {
    LASTINPUTINFO lii;
    lii.cbSize = sizeof(LASTINPUTINFO);
    if (!GetLastInputInfo(&lii)) {
        return 0;
    }
    return (DWORD)(GetTickCount() - lii.dwTime);
}

DWORD KeepAlive_GetNudgeCount(void) {
    return g_nudgeCount;
}

BOOL KeepAlive_GetLastNudgeTime(SYSTEMTIME *outTime) {
    if (!g_hasNudged || !outTime) {
        return FALSE;
    }
    *outTime = g_lastNudgeTime;
    return TRUE;
}

static void NudgeMouseRandomly(void) {
    int dx = 0;
    int dy = 0;

    /* Pick a small random offset in [-3, 3] pixels, non-zero. */
    while (dx == 0 && dy == 0) {
        dx = (rand() % 7) - 3;
        dy = (rand() % 7) - 3;
    }

    INPUT input;
    ZeroMemory(&input, sizeof(input));
    input.type = INPUT_MOUSE;
    input.mi.dx = (LONG)dx;
    input.mi.dy = (LONG)dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;

    if (SendInput(1, &input, sizeof(INPUT)) > 0) {
        g_nudgeCount++;
        GetLocalTime(&g_lastNudgeTime);
        g_hasNudged = TRUE;
    }
}

void KeepAlive_Tick(void) {
    if (g_paused) {
        return;
    }

    if (KeepAlive_IsScreenLocked()) {
        return;
    }

    DWORD idleMs = KeepAlive_GetIdleTimeMs();
    if (idleMs >= KeepAlive_GetIntervalMs()) {
        NudgeMouseRandomly();
    }
}
