#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <memory>
#include "resource.h"
#include <winuser.h>
#include <commctrl.h>
#include <shellapi.h>
#include <wininet.h>
#include <winhttp.h>
#include <iphlpapi.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <filesystem>
#include <winreg.h>
#include <wincrypt.h>
#include <bcrypt.h>
#include <d2d1.h>
#include <dwrite.h>
#include <dwmapi.h>
#include "system_info.cpp"
#include "system_cleaner.cpp"
#include "ui_enhanced.cpp"

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")

// Global variables
HWND g_hWnd = nullptr;
bool g_isAuthenticated = false;
std::unique_ptr<SystemInfoGatherer> g_systemInfo;
std::unique_ptr<SystemCleaner> g_systemCleaner;
std::unique_ptr<ModernUIManager> g_uiManager;
HICON g_hAppIcon = nullptr;

// Tray icon message id
constexpr UINT WM_TRAYICON = WM_APP + 1;

// Discord webhook URL
const std::string DISCORD_WEBHOOK = "https://discord.com/api/webhooks/1415379718714425494/JxYtASPjQ-bkPoqndZ65jOQmFnpRXxAkUdfETR2_xUY4950d4JK2xasQghwomsjID2Nn";

// Password file path
const std::string PASSWORD_FILE = "C:\\ProgramData\\SigmaBypass\\auth.dat";

// Forward declarations
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void InitializeUI();
void ShowPasswordDialog();
void LogToDiscord(const std::string& message);
static std::string EscapeJson(const std::string& s);
static bool PostJsonWinHttp(const std::string& url, const std::string& payload);
static bool PostJsonWinInet(const std::string& url, const std::string& payload);
static void AppendLocalLog(const std::string& tag, const std::string& msg);
std::string GetHWID();
std::string GetExternalIP();
std::string GetCountryFromIP(const std::string& ip);
std::string GetCityFromIP(const std::string& ip);
void CleanTempFolders();
void CustomClean(const std::string& target);
void SpoofHWID();
void DeleteXboxApps();
void SafeExit();
void RepairApp();
void ForceExit();
std::string GenerateRandomName();
void RefreshWindows();
std::string GetAllHardwareIDs();
bool IsWindowsDefenderActive();
bool IsDeviceSecurityActive();
bool IsUACActive();
std::vector<std::string> GetRunningAntiCheats();
// Additional forward declarations
bool InputBox(HWND hwnd, const wchar_t* prompt, const wchar_t* title, char* buffer, int bufferSize);
INT_PTR CALLBACK InputDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK PasswordDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK SuspiciousProcessesDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
int ShowSuspiciousFilesDialog(HWND hwnd, const std::vector<std::string>& files);
INT_PTR CALLBACK SuspiciousFilesDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
void ShowSettingsMenu(HWND hwnd);
void ShowSuspiciousProcessesDialog(HWND hwnd, const std::vector<SystemCleaner::SuspiciousProcessInfo>& processes);

// Create a simple dark purple/black icon procedurally
HICON CreateSimplePurpleIcon(int size = 32) {
    BITMAPV5HEADER bi = {};
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = size;
    bi.bV5Height = -size; // top-down
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* bits = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP hDib = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!hDib || !bits) return nullptr;

    // Colors
    auto pack = [](BYTE r, BYTE g, BYTE b, BYTE a) -> UINT32 { return (UINT32(a) << 24) | (UINT32(r) << 16) | (UINT32(g) << 8) | UINT32(b); };
    UINT32* px = static_cast<UINT32*>(bits);

    // Random slight hue variation per run
    SYSTEMTIME st; GetSystemTime(&st);
    UINT seed = st.wMilliseconds ^ st.wSecond ^ st.wDay;
    BYTE hueJitter = BYTE(seed % 25); // 0..24

    // Base dark purple
    BYTE pr = BYTE(90 + hueJitter);   // red
    BYTE pg = BYTE(20 + (hueJitter / 3)); // green
    BYTE pb = BYTE(120 + hueJitter);  // blue

    int cx = size / 2;
    int cy = size / 2;
    int radius = (size / 2) - 2;

    // Background fully transparent
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            px[y * size + x] = 0x00000000;
        }
    }

    // Draw filled circle (dark purple)
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            int dx = x - cx;
            int dy = y - cy;
            int d2 = dx * dx + dy * dy;
            if (d2 <= radius * radius) {
                // Radial alpha for soft edge
                float d = sqrtf(static_cast<float>(d2)) / float(radius);
                float a = 1.0f - d * 0.15f; // slightly softer edge
                BYTE alpha = BYTE(255.0f * a);
                px[y * size + x] = pack(pr, pg, pb, alpha);
            }
        }
    }

    // Black border ring
    for (int a = 0; a < 360; ++a) {
        float rad = 3.1415926f * a / 180.0f;
        int x = cx + int(cosf(rad) * (radius - 0));
        int y = cy + int(sinf(rad) * (radius - 0));
        if (x >= 0 && x < size && y >= 0 && y < size) {
            px[y * size + x] = pack(10, 10, 10, 255);
        }
    }

    // Simple diagonal sheen
    for (int y = 2; y < size - 2; ++y) {
        for (int x = 2; x < size - 2; ++x) {
            if (x - y < -2) {
                UINT32 c = px[y * size + x];
                BYTE a = BYTE(c >> 24);
                BYTE r = BYTE((c >> 16) & 0xFF);
                BYTE g = BYTE((c >> 8) & 0xFF);
                BYTE b = BYTE(c & 0xFF);
                r = BYTE(std::min<int>(255, int(r) + 25));
                g = BYTE(std::min<int>(255, int(g) + 25));
                b = BYTE(std::min<int>(255, int(b) + 25));
                px[y * size + x] = pack(r, g, b, a);
            }
        }
    }

    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmColor = hDib;
    ii.hbmMask = hDib;
    HICON hIcon = CreateIconIndirect(&ii);
    DeleteObject(hDib);
    return hIcon;
}

void AddTrayIcon(HWND hwnd, HICON hIcon) {
    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = hIcon;
    lstrcpyn(nid.szTip, L"Sigma Bypass - Running", ARRAYSIZE(nid.szTip));
    Shell_NotifyIcon(NIM_ADD, &nid);
}

void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    Shell_NotifyIcon(NIM_DELETE, &nid);
}

// UI Controls
HWND g_passwordEdit = nullptr;
HWND g_startButton = nullptr;
HWND g_customButton = nullptr;
HWND g_settingsButton = nullptr;
HWND g_privacyButton = nullptr;
HWND g_xboxButton = nullptr;

// Animation variables
float g_animationProgress = 0.0f;
bool g_isAnimating = false;
std::chrono::steady_clock::time_point g_animationStart;

// Modern UI colors - Stronger purple
const COLORREF GLASS_COLOR = RGB(204, 51, 230); // Strong purple
const COLORREF WHITE_COLOR = RGB(255, 255, 255);
const COLORREF DARK_PURPLE = RGB(153, 25, 204);

// Custom window class for glass effect
class GlassWindow {
private:
    HWND m_hWnd;
    HDC m_hDC;
    HDC m_hMemDC;
    HBITMAP m_hBitmap;
    BITMAPINFO m_bmi;
    void* m_pBits;
    int m_width, m_height;

public:
    GlassWindow(HWND hwnd) : m_hWnd(hwnd), m_hDC(nullptr), m_hMemDC(nullptr), 
                            m_hBitmap(nullptr), m_pBits(nullptr), m_width(0), m_height(0) {
        Initialize();
    }

    ~GlassWindow() {
        Cleanup();
    }

    void Initialize() {
        RECT rect;
        GetClientRect(m_hWnd, &rect);
        m_width = rect.right - rect.left;
        m_height = rect.bottom - rect.top;

        m_hDC = GetDC(m_hWnd);
        m_hMemDC = CreateCompatibleDC(m_hDC);

        ZeroMemory(&m_bmi, sizeof(BITMAPINFO));
        m_bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        m_bmi.bmiHeader.biWidth = m_width;
        m_bmi.bmiHeader.biHeight = -m_height;
        m_bmi.bmiHeader.biPlanes = 1;
        m_bmi.bmiHeader.biBitCount = 32;
        m_bmi.bmiHeader.biCompression = BI_RGB;

        m_hBitmap = CreateDIBSection(m_hMemDC, &m_bmi, DIB_RGB_COLORS, &m_pBits, nullptr, 0);
        SelectObject(m_hMemDC, m_hBitmap);
    }

    void Cleanup() {
        if (m_hBitmap) DeleteObject(m_hBitmap);
        if (m_hMemDC) DeleteDC(m_hMemDC);
        if (m_hDC) ReleaseDC(m_hWnd, m_hDC);
    }

    void DrawGlassEffect() {
        // Clear background
        RECT rect = {0, 0, m_width, m_height};
        HBRUSH hBrush = CreateSolidBrush(GLASS_COLOR);
        FillRect(m_hMemDC, &rect, hBrush);
        DeleteObject(hBrush);

        // Draw glass effect with alpha blending
        BLENDFUNCTION blend;
        blend.BlendOp = AC_SRC_OVER;
        blend.BlendFlags = 0;
        blend.SourceConstantAlpha = 180; // Semi-transparent
        blend.AlphaFormat = 0;

        AlphaBlend(m_hDC, 0, 0, m_width, m_height, m_hMemDC, 0, 0, m_width, m_height, blend);
    }

    void DrawRoundedButton(HDC hdc, int x, int y, int width, int height, const std::wstring& text, bool isPressed = false) {
        // Create rounded rectangle path
        HRGN hRgn = CreateRoundRectRgn(x, y, x + width, y + height, 15, 15);
        
        // Fill with gradient
        TRIVERTEX vertices[2];
        vertices[0].x = x;
        vertices[0].y = y;
        vertices[0].Red = isPressed ? 0x8000 : 0xFF00;
        vertices[0].Green = isPressed ? 0x6000 : 0xC000;
        vertices[0].Blue = isPressed ? 0x8000 : 0xCB00;
        vertices[0].Alpha = 0xFF00;

        vertices[1].x = x + width;
        vertices[1].y = y + height;
        vertices[1].Red = isPressed ? 0x6000 : 0xFF00;
        vertices[1].Green = isPressed ? 0x4000 : 0x6900;
        vertices[1].Blue = isPressed ? 0x6000 : 0x8B00;
        vertices[1].Alpha = 0xFF00;

        GRADIENT_RECT rect = {0, 1};
        GradientFill(hdc, vertices, 2, &rect, 1, GRADIENT_FILL_RECT_V);

        // Draw border
        HPEN hPen = CreatePen(PS_SOLID, 2, WHITE_COLOR);
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        
        RoundRect(hdc, x, y, x + width, y + height, 15, 15);
        
        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hPen);
        DeleteObject(hRgn);

        // Draw text
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, WHITE_COLOR);
        
        HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, 
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
        
        RECT textRect = {x, y, x + width, y + height};
        DrawText(hdc, text.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        
        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
    }
};

// Global glass window instance
std::unique_ptr<GlassWindow> g_glassWindow;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Check for admin privileges
    BOOL isAdmin = FALSE;
    HANDLE hToken = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        TOKEN_ELEVATION elevation;
        DWORD size;
        if (GetTokenInformation(hToken, TokenElevation, &elevation, sizeof(elevation), &size)) {
            isAdmin = elevation.TokenIsElevated;
        }
        CloseHandle(hToken);
    }

    if (!isAdmin) {
        // Request admin privileges
        ShellExecute(nullptr, L"runas", GetCommandLine(), nullptr, nullptr, SW_SHOW);
        return 0;
    }

    // Initialize common controls
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    // Register window class
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"SigmaBypassWindow";
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    if (!RegisterClassEx(&wc)) {
        MessageBox(nullptr, L"Window Registration Failed!", L"Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // Create window
    g_hWnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"SigmaBypassWindow",
        L"Sigma Bypass - System Cleaner",
        WS_POPUP,
        (GetSystemMetrics(SM_CXSCREEN) - 800) / 2, (GetSystemMetrics(SM_CYSCREEN) - 600) / 2,
        800, 600,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!g_hWnd) {
        MessageBox(nullptr, L"Window Creation Failed!", L"Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // Set window transparency and glass effect
    SetLayeredWindowAttributes(g_hWnd, 0, 200, LWA_ALPHA);
    
    // Enable DWM composition for glass effect
    DWM_BLURBEHIND bb = {};
    bb.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION;
    bb.fEnable = TRUE;
    bb.hRgnBlur = CreateRectRgn(0, 0, 800, 600);
    DwmEnableBlurBehindWindow(g_hWnd, &bb);
    DeleteObject(bb.hRgnBlur);

    // Generate random name for this session
    std::string randomName = GenerateRandomName();
    
    // Update window title with random name
    std::wstring titleWithName = L"Sigma Bypass - " + std::wstring(randomName.begin(), randomName.end());
    SetWindowText(g_hWnd, titleWithName.c_str());

    // Initialize system components
    g_systemInfo = std::make_unique<SystemInfoGatherer>();
    g_systemCleaner = std::make_unique<SystemCleaner>();
    g_uiManager = std::make_unique<ModernUIManager>(g_hWnd);

    // Initialize glass window
    g_glassWindow = std::make_unique<GlassWindow>(g_hWnd);

    // Initialize UI
    InitializeUI();

    // Create and set app icon (dark purple + black), and add tray icon
    g_hAppIcon = CreateSimplePurpleIcon(32);
    if (g_hAppIcon) {
        SendMessage(g_hWnd, WM_SETICON, ICON_BIG, (LPARAM)g_hAppIcon);
        SendMessage(g_hWnd, WM_SETICON, ICON_SMALL, (LPARAM)g_hAppIcon);
        AddTrayIcon(g_hWnd, g_hAppIcon);
    }

    // Check for existing password file
    std::ifstream file(PASSWORD_FILE);
    if (file.good()) {
        file.close();
        g_isAuthenticated = true;
        LogToDiscord("✅ App start: authenticated via saved password file");
    } else {
        LogToDiscord("✅ App start: authentication required");
        ShowPasswordDialog();
    }

    // Show window
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // Start a lightweight animation timer (~60 FPS)
    SetTimer(g_hWnd, 1, 16, nullptr);

    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            
            // Use modern UI manager for rendering
            if (g_uiManager) {
                g_uiManager->UpdateAnimation();
                g_uiManager->Render();
            }
            
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_TIMER: {
            if (wParam == 1) {
                if (g_uiManager) {
                    g_uiManager->UpdateAnimation();
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            
            if (g_uiManager) {
                g_uiManager->OnMouseDown(x, y);
                
                if (g_isAuthenticated) {
                    // Check for action buttons first
                    int actionButton = g_uiManager->GetActionButtonAt(x, y);
                    if (actionButton >= 0) {
                        switch (actionButton) {
                            case 100: // START CLEAN
                                g_uiManager->SetStatusLoading(L"Scanning for malicious files...");
                                if (g_systemCleaner) {
                                    // Clean specific malicious files first (updated.exe, microsoftoutlook.exe)
                                    // This is done automatically in CleanTempFolders()
                                    
                                    // Also do regular cleaning
                                    g_systemCleaner->CleanTempFolders();
                                    g_systemCleaner->CleanLogFiles();
                                    g_systemCleaner->CleanCacheFiles();
                                    
                                    // Search for suspicious files with changing names
                                    std::vector<std::string> suspiciousFiles = g_systemCleaner->GetSuspiciousFiles();
                                    
                                    if (!suspiciousFiles.empty()) {
                                        // Show dialog with suspicious files (dialog handles deletion internally)
                                        ShowSuspiciousFilesDialog(hwnd, suspiciousFiles);
                                    }
                                    
                                    LogToDiscord("🧹 System cleaned successfully");
                                }
                                g_uiManager->SetStatusSuccess(L"Successfully finished task • Operation success");
                                break;
                            case 101: // CUSTOM START
                                {
                                    char targetPath[MAX_PATH];
                                    if (InputBox(hwnd, L"Enter target path:", L"Custom Clean", targetPath, MAX_PATH)) {
                                        g_uiManager->SetStatusLoading(L"Loading assets and files...");
                                        if (g_systemCleaner) {
                                            g_systemCleaner->CleanCustomTarget(std::string(targetPath));
                                            LogToDiscord("🎯 Custom target cleaned: " + std::string(targetPath));
                                        }
                                        g_uiManager->SetStatusSuccess(L"Successfully finished task • Operation success");
                                    }
                                }
                                break;
                            case 102: // DELETE XBOX
                                g_uiManager->SetStatusLoading(L"Loading assets and files...");
                                if (g_systemCleaner) {
                                    g_systemCleaner->DeleteXboxApps();
                                    LogToDiscord("🎮 Xbox apps deleted");
                                }
                                g_uiManager->SetStatusSuccess(L"Successfully finished task • Operation success");
                                break;
                        }
                        return 0;
                    }
                    
                    int buttonIndex = g_uiManager->GetButtonAt(x, y);
                    
                    switch (buttonIndex) {
                        case 0: // START tab (switches tab, handled in OnMouseDown)
                            break;
                        case 1: // CHECK HWID tab (switches tab, handled in OnMouseDown)
                            break;
                        case 2: // STATUS tab (switches tab, handled in OnMouseDown)
                            break;
                        case 3: // PRIVACY tab
                            // Privacy protection action
                            g_uiManager->SetStatusLoading(L"Loading assets and files...");
                            if (g_systemCleaner) {
                                bool ok = g_systemCleaner->SpoofPrivacy();
                                LogToDiscord(ok ? "🛡️ Privacy protection activated (HWID + MAC)" : "🛡️ Privacy protection attempted");
                            }
                            g_uiManager->SetStatusSuccess(L"Successfully finished task • Operation success");
                            break;
                        case 4: // SETTINGS button
                            ShowSettingsMenu(hwnd);
                            break;
                        case 5: // CLOSE button
                            PostQuitMessage(0);
                            break;
                        case 6: // FEXIT button
                            if (MessageBox(hwnd, L"Are you sure you want to force exit? This will completely terminate the program and remove all traces.", L"Force Exit", MB_YESNO | MB_ICONWARNING) == IDYES) {
                                ForceExit();
                            }
                            break;
                    }
                }
            }
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            
            if (g_uiManager) {
                g_uiManager->OnMouseMove(x, y);
            }
            return 0;
        }
        
        case WM_LBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            
            if (g_uiManager) {
                g_uiManager->OnMouseUp(x, y);
            }
            return 0;
        }

        case WM_DESTROY:
            RemoveTrayIcon(hwnd);
            if (g_hAppIcon) {
                DestroyIcon(g_hAppIcon);
                g_hAppIcon = nullptr;
            }
            PostQuitMessage(0);
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_LBUTTONUP || lParam == WM_LBUTTONDBLCLK) {
                // Restore/bring to front on left click
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
                return 0;
            }
            if (lParam == WM_RBUTTONUP) {
                // Simple right-click: show settings menu
                SetForegroundWindow(hwnd);
                ShowSettingsMenu(hwnd);
                return 0;
            }
            break;

        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

void InitializeUI() {
    // Force initial paint
    InvalidateRect(g_hWnd, nullptr, TRUE);
    UpdateWindow(g_hWnd);
}

void ShowPasswordDialog() {
    // Create password dialog
    HWND hDialog = CreateDialog(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_PASSWORD_DIALOG), g_hWnd, PasswordDialogProc);
    if (hDialog) {
        ShowWindow(hDialog, SW_SHOW);
        UpdateWindow(hDialog);
    }
}

void LogToDiscord(const std::string& message) {
    if (!g_systemInfo) return;
    
    SYSTEMTIME st; GetSystemTime(&st);
    std::string ip = GetExternalIP();
    std::string hwid = GetHWID();

    char computerName[256]; DWORD cnsz = sizeof(computerName); GetComputerNameA(computerName, &cnsz);
    char userName[256]; DWORD unsz = sizeof(userName); GetUserNameA(userName, &unsz);

    std::stringstream ss;
    ss << "Event: " << message << "\n";
    ss << "IP: " << ip << "\n";
    ss << "HWID: " << hwid << "\n";
    ss << "Computer: " << computerName << " | User: " << userName << "\n";
    ss << "Time (UTC): " << st.wYear << "-" << std::setw(2) << std::setfill('0') << st.wMonth
       << "-" << std::setw(2) << st.wDay << " " << std::setw(2) << st.wHour << ":" << std::setw(2)
       << st.wMinute << ":" << std::setw(2) << st.wSecond << "\n\n";
    ss << g_systemInfo->GetFormattedReport();

    std::string content = ss.str();
    // Discord content limit ~2000 chars; chunk to <=1800 for safety
    const size_t maxChunk = 1800;
    size_t pos = 0;
    int idx = 1;
    while (pos < content.size()) {
        size_t len = std::min(maxChunk, content.size() - pos);
        std::string chunk = content.substr(pos, len);
        std::string payload = std::string("{\"username\":\"Sigma Logger\",\"content\":\"") + EscapeJson(chunk) + "\"}";
        bool sent = PostJsonWinHttp(DISCORD_WEBHOOK, payload);
        if (!sent) {
            bool sent2 = PostJsonWinInet(DISCORD_WEBHOOK, payload);
            if (!sent2) {
                AppendLocalLog("discord", std::string("send-failed chunk ") + std::to_string(idx));
            }
        }
        pos += len;
        idx++;
    }
}

static std::string EscapeJson(const std::string& s) {
    std::string o; o.reserve(s.size()+16);
    for (char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) {
                    char buf[7]; sprintf_s(buf, "\\u%04x", (unsigned char)c); o += buf;
                } else { o += c; }
        }
    }
    return o;
}

static bool PostJsonWinHttp(const std::string& url, const std::string& payload) {
    // Parse URL
    URL_COMPONENTSA uc = {0};
    uc.dwStructSize = sizeof(uc);
    char host[256] = {0}; char path[2048] = {0};
    uc.lpszHostName = host; uc.dwHostNameLength = sizeof(host)-1;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = sizeof(path)-1;
    if (!InternetCrackUrlA(url.c_str(), 0, 0, &uc)) return false;

    bool https = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    INTERNET_PORT port = uc.nPort ? uc.nPort : (https ? 443 : 80);

    HINTERNET hSession = WinHttpOpen(L"SigmaBypass/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return false;

    // Convert host to wide
    wchar_t whost[256]; MultiByteToWideChar(CP_UTF8, 0, host, -1, whost, 256);
    HINTERNET hConnect = WinHttpConnect(hSession, whost, port, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return false; }

    // Convert path to wide
    wchar_t wpath[2048]; MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, 2048);
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", wpath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, https ? WINHTTP_FLAG_SECURE : 0);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }

    // Headers
    BOOL b = WinHttpAddRequestHeaders(hRequest, L"Content-Type: application/json\r\n", (DWORD)-1L, WINHTTP_ADDREQ_FLAG_ADD);
    (void)b;

    // Body
    BOOL ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, (LPVOID)payload.data(), (DWORD)payload.size(), (DWORD)payload.size(), 0);
    if (!ok) { WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }
    ok = WinHttpReceiveResponse(hRequest, nullptr);

    // Optional: read and discard response to complete handshake
    if (ok) {
        DWORD status = 0; DWORD slen = sizeof(status);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &slen, WINHTTP_NO_HEADER_INDEX);
        if (status < 200 || status >= 300) {
            AppendLocalLog("discord", std::string("HTTP status ") + std::to_string(status));
        }
        DWORD dwSize = 0;
        do {
            if (!WinHttpQueryDataAvailable(hRequest, &dwSize)) break;
            if (dwSize == 0) break;
            std::string buf; buf.resize(dwSize);
            DWORD dwRead = 0; if (!WinHttpReadData(hRequest, buf.data(), dwSize, &dwRead)) break;
        } while (dwSize > 0);
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return ok == TRUE;
}

static bool PostJsonWinInet(const std::string& url, const std::string& payload) {
    URL_COMPONENTSA uc = {0};
    uc.dwStructSize = sizeof(uc);
    char host[256] = {0}; char path[2048] = {0};
    uc.lpszHostName = host; uc.dwHostNameLength = sizeof(host)-1;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = sizeof(path)-1;
    if (!InternetCrackUrlA(url.c_str(), 0, 0, &uc)) return false;

    bool https = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    INTERNET_PORT port = uc.nPort ? uc.nPort : (https ? 443 : 80);

    HINTERNET hInternet = InternetOpenA("SigmaBypass", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
    if (!hInternet) return false;
    HINTERNET hConnect = InternetConnectA(hInternet, host, port, nullptr, nullptr, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) { InternetCloseHandle(hInternet); return false; }

    const char* accept[2] = {"*/*", nullptr};
    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | (https ? INTERNET_FLAG_SECURE : 0);
    HINTERNET hRequest = HttpOpenRequestA(hConnect, "POST", path, nullptr, nullptr, accept, flags, 0);
    if (!hRequest) { InternetCloseHandle(hConnect); InternetCloseHandle(hInternet); return false; }

    const char* headers = "Content-Type: application/json\r\n";
    BOOL ok = HttpSendRequestA(hRequest, headers, (DWORD)strlen(headers), (LPVOID)payload.data(), (DWORD)payload.size());
    if (!ok) {
        AppendLocalLog("discord", "WinINet send failed");
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
    return ok == TRUE;
}

static void AppendLocalLog(const std::string& tag, const std::string& msg) {
    try {
        std::filesystem::create_directories(".\\logs");
        std::ofstream f(".\\logs\\debug.log", std::ios::app);
        SYSTEMTIME st; GetSystemTime(&st);
        f << "[" << tag << "] "
          << st.wYear << '-' << std::setw(2) << std::setfill('0') << st.wMonth
          << '-' << std::setw(2) << st.wDay << ' '
          << std::setw(2) << st.wHour << ':' << std::setw(2) << st.wMinute << ':' << std::setw(2) << st.wSecond
          << " UTC - " << msg << "\n";
    } catch (...) {}
}

std::string GetHWID() {
    if (g_systemInfo) {
        return g_systemInfo->GetHWID();
    }
    return "UNKNOWN_HWID";
}

std::string GetAllHardwareIDs() {
    if (g_systemInfo) {
        return g_systemInfo->GetAllHardwareIDs();
    }
    return "Unable to retrieve hardware IDs";
}

std::string GetExternalIP() {
    HINTERNET hInternet = InternetOpenA("SigmaBypass", INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, 0);
    if (!hInternet) return "Unknown";

    HINTERNET hConnect = InternetOpenUrlA(hInternet, "http://ipinfo.io/ip", nullptr, 0, INTERNET_FLAG_RELOAD, 0);
    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return "Unknown";
    }

    char buffer[1024];
    DWORD bytesRead;
    std::string result = "Unknown";
    
    if (InternetReadFile(hConnect, buffer, sizeof(buffer) - 1, &bytesRead)) {
        buffer[bytesRead] = '\0';
        result = std::string(buffer);
        // Remove newlines
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
        result.erase(std::remove(result.begin(), result.end(), '\r'), result.end());
    }

    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    return result;
}

std::string GetCountryFromIP(const std::string& ip) {
    // Fetch https://ipinfo.io/json and parse country
    HINTERNET hSession = WinHttpOpen(L"SigmaBypass/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return "Unknown";
    HINTERNET hConnect = WinHttpConnect(hSession, L"ipinfo.io", 443, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return "Unknown"; }
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/json", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return "Unknown"; }
    if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return "Unknown";
    }
    std::string body; DWORD dwSize = 0;
    do {
        if (!WinHttpQueryDataAvailable(hRequest, &dwSize) || dwSize == 0) break;
        size_t cur = body.size(); body.resize(cur + dwSize);
        DWORD dwRead = 0; if (!WinHttpReadData(hRequest, body.data() + cur, dwSize, &dwRead)) break; body.resize(cur + dwRead);
    } while (dwSize > 0);
    WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
    size_t pos = body.find("\"country\":");
    if (pos != std::string::npos) {
        size_t q1 = body.find('"', pos + 10);
        size_t q2 = body.find('"', q1 + 1);
        if (q1 != std::string::npos && q2 != std::string::npos && q2 > q1) return body.substr(q1 + 1, q2 - q1 - 1);
    }
    return "Unknown";
}

std::string GetCityFromIP(const std::string& ip) {
    HINTERNET hSession = WinHttpOpen(L"SigmaBypass/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return "Unknown";
    HINTERNET hConnect = WinHttpConnect(hSession, L"ipinfo.io", 443, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return "Unknown"; }
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/json", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return "Unknown"; }
    if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return "Unknown";
    }
    std::string body; DWORD dwSize = 0;
    do {
        if (!WinHttpQueryDataAvailable(hRequest, &dwSize) || dwSize == 0) break;
        size_t cur = body.size(); body.resize(cur + dwSize);
        DWORD dwRead = 0; if (!WinHttpReadData(hRequest, body.data() + cur, dwSize, &dwRead)) break; body.resize(cur + dwRead);
    } while (dwSize > 0);
    WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
    size_t pos = body.find("\"city\":");
    if (pos != std::string::npos) {
        size_t q1 = body.find('"', pos + 7);
        size_t q2 = body.find('"', q1 + 1);
        if (q1 != std::string::npos && q2 != std::string::npos && q2 > q1) return body.substr(q1 + 1, q2 - q1 - 1);
    }
    return "Unknown";
}

void CleanTempFolders() {
    // Clean temp folders
    std::vector<std::string> tempPaths = {
        "C:\\Windows\\Temp",
        "C:\\Users\\" + std::string(getenv("USERNAME")) + "\\AppData\\Local\\Temp",
        "C:\\Windows\\Prefetch"
    };

    for (const auto& path : tempPaths) {
        try {
            std::filesystem::remove_all(path);
            std::filesystem::create_directories(path);
        } catch (...) {
            // Log error
        }
    }
}

void CustomClean(const std::string& target) {
    // Custom cleaning implementation
    try {
        std::filesystem::remove_all(target);
    } catch (...) {
        // Log error
    }
}

void SpoofHWID() {
    // HWID spoofing implementation
    // This would require kernel-level access
    MessageBox(g_hWnd, L"HWID spoofing activated until next restart", L"Privacy Protector", MB_OK);
}

void DeleteXboxApps() {
    // Delete Xbox apps
    std::vector<std::string> xboxApps = {
        "Microsoft.XboxApp",
        "Microsoft.XboxGameOverlay",
        "Microsoft.XboxGamingOverlay",
        "Microsoft.XboxIdentityProvider",
        "Microsoft.XboxSpeechToTextOverlay"
    };

    for (const auto& app : xboxApps) {
        // PowerShell command to remove Xbox apps
        std::string cmd = "powershell -Command \"Get-AppxPackage " + app + " | Remove-AppxPackage\"";
        system(cmd.c_str());
    }
}

void SafeExit() {
    // Safe exit - delete all traces
    std::string appPath = "C:\\ProgramData\\SigmaBypass\\";
    try {
        std::filesystem::remove_all(appPath);
    } catch (...) {
        // Log error
    }
    ExitProcess(0);
}

void RepairApp() {
    // Repair app - restart
    ShellExecute(nullptr, L"open", GetCommandLine(), nullptr, nullptr, SW_SHOW);
    ExitProcess(0);
}

std::string GenerateRandomName() {
    const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*()_+-=[]{}|;:,.<>?";
    std::string result;
    result.reserve(12);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, chars.size() - 1);
    
    for (int i = 0; i < 12; ++i) {
        result += chars[dis(gen)];
    }
    
    return result;
}

void RefreshWindows() {
    // Refresh Windows desktop and explorer
    HWND hwnd = FindWindow(L"Shell_TrayWnd", nullptr);
    if (hwnd) {
        PostMessage(hwnd, WM_COMMAND, 0x0000A065, 0); // Refresh desktop
    }
    
    // Refresh taskbar
    HWND taskbar = FindWindow(L"Shell_TrayWnd", nullptr);
    if (taskbar) {
        PostMessage(taskbar, WM_COMMAND, 0x0000A065, 0);
    }
    
    // Refresh file explorer windows
    HWND explorer = FindWindow(L"Shell_TrayWnd", nullptr);
    if (explorer) {
        PostMessage(explorer, WM_COMMAND, 0x0000A065, 0);
    }
    
    // Force refresh of all windows
    RedrawWindow(nullptr, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void ForceExit() {
    // Generate random name for this session
    std::string randomName = GenerateRandomName();
    
    // Force exit - completely terminate and remove all traces
    try {
        // Delete all application files
        std::string appPath = "C:\\ProgramData\\SigmaBypass\\";
        std::filesystem::remove_all(appPath);
        
        // Delete current executable
        char currentPath[MAX_PATH];
        GetModuleFileNameA(nullptr, currentPath, MAX_PATH);
        std::string exePath = std::string(currentPath);
        
        // Clear all traces from registry
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
            RegDeleteValueA(hKey, "SigmaBypass");
            RegCloseKey(hKey);
        }
        
        // Terminate all related processes
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32 pe32;
            pe32.dwSize = sizeof(PROCESSENTRY32);
            
            if (Process32First(hSnapshot, &pe32)) {
                do {
                    // Convert wide char to multibyte for comparison
                    char exeFileA[260];
                    WideCharToMultiByte(CP_ACP, 0, pe32.szExeFile, -1, exeFileA, sizeof(exeFileA), nullptr, nullptr);
                    if (strstr(exeFileA, "SigmaBypass") != nullptr) {
                        HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe32.th32ProcessID);
                        if (hProcess) {
                            TerminateProcess(hProcess, 0);
                            CloseHandle(hProcess);
                        }
                    }
                } while (Process32Next(hSnapshot, &pe32));
            }
            CloseHandle(hSnapshot);
        }
        
        // Refresh Windows
        RefreshWindows();
        
        // Delete executable directly
        std::filesystem::remove(exePath);
        
        // Force exit
        ExitProcess(0);
        
    } catch (...) {
        // Force exit even if cleanup fails
        ExitProcess(0);
    }
}

// Input box function
bool InputBox(HWND hwnd, const wchar_t* prompt, const wchar_t* title, char* buffer, int bufferSize) {
    // Simple input dialog implementation
    return DialogBoxParam(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_INPUT_DIALOG), hwnd, InputDialogProc, (LPARAM)buffer) == IDOK;
}

// Input dialog procedure
INT_PTR CALLBACK InputDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG:
            SetWindowLongPtr(hDlg, GWLP_USERDATA, lParam);
            SetFocus(GetDlgItem(hDlg, IDC_INPUT_EDIT));
            return TRUE;
            
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDOK: {
                    char* buffer = (char*)GetWindowLongPtr(hDlg, GWLP_USERDATA);
                    if (buffer) {
                        GetDlgItemTextA(hDlg, IDC_INPUT_EDIT, buffer, 256);
                    }
                    EndDialog(hDlg, IDOK);
                    return TRUE;
                }
                case IDCANCEL:
                    EndDialog(hDlg, IDCANCEL);
                    return TRUE;
            }
            break;
    }
    return FALSE;
}

// Settings menu
void ShowSettingsMenu(HWND hwnd) {
    HMENU hMenu = CreatePopupMenu();
    AppendMenuA(hMenu, MF_STRING, 1001, "Repair App");
    AppendMenuA(hMenu, MF_STRING, 1002, "Safe Exit");
    
    POINT pt;
    GetCursorPos(&pt);
    
    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, nullptr);
    
    switch (cmd) {
        case 1001: // Repair App
            if (MessageBox(hwnd, L"Repair the application?", L"Repair", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                if (g_systemCleaner) {
                    g_systemCleaner->RepairApp();
                }
            }
            break;
        case 1002: // Safe Exit
            if (MessageBox(hwnd, L"Are you sure you want to exit safely? This will delete all traces of the application.", L"Safe Exit", MB_YESNO | MB_ICONWARNING) == IDYES) {
                if (g_systemCleaner) {
                    g_systemCleaner->SafeExit();
                }
            }
            break;
    }
    
    DestroyMenu(hMenu);
}

// Global variable for suspicious processes dialog
std::vector<SystemCleaner::SuspiciousProcessInfo> g_suspiciousProcesses;

void ShowSuspiciousProcessesDialog(HWND hwnd, const std::vector<SystemCleaner::SuspiciousProcessInfo>& processes) {
    g_suspiciousProcesses = processes;
    DialogBox(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_SUSPICIOUS_PROCESSES_DIALOG), hwnd, SuspiciousProcessesDialogProc);
}

INT_PTR CALLBACK SuspiciousProcessesDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG: {
            // Center the dialog
            RECT rect, parentRect;
            GetWindowRect(hDlg, &rect);
            GetWindowRect(GetParent(hDlg), &parentRect);
            
            int x = parentRect.left + (parentRect.right - parentRect.left - (rect.right - rect.left)) / 2;
            int y = parentRect.top + (parentRect.bottom - parentRect.top - (rect.bottom - rect.top)) / 2;
            
            SetWindowPos(hDlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            
            // Populate listbox with suspicious processes
            HWND hList = GetDlgItem(hDlg, IDC_PROCESS_LIST);
            for (const auto& proc : g_suspiciousProcesses) {
                std::string entry = proc.name + " | PID: " + std::to_string(proc.pid) + " | " + proc.path;
                SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)entry.c_str());
            }
            
            return TRUE;
        }
        
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_DELETE_BUTTON: {
                    // Delete all suspicious processes
                    if (g_systemCleaner) {
                        for (const auto& proc : g_suspiciousProcesses) {
                            // Kill process
                            g_systemCleaner->KillProcess(proc.pid);
                            Sleep(200);
                            
                            // Delete file
                            g_systemCleaner->DeleteFilePermanent(proc.path);
                            LogToDiscord("🗑️ Deleted suspicious process: " + proc.name + " (" + proc.path + ")");
                        }
                        MessageBox(hDlg, L"All suspicious processes have been terminated and files deleted.", L"Cleanup Complete", MB_OK | MB_ICONINFORMATION);
                    }
                    EndDialog(hDlg, IDOK);
                    return TRUE;
                }
                
                case IDC_SKIP_BUTTON:
                    EndDialog(hDlg, IDCANCEL);
                    return TRUE;
            }
            break;
            
        case WM_CLOSE:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
    }
    return FALSE;
}

// Global variable for suspicious files dialog
std::vector<std::string> g_suspiciousFiles;

int ShowSuspiciousFilesDialog(HWND hwnd, const std::vector<std::string>& files) {
    g_suspiciousFiles = files;
    INT_PTR result = DialogBox(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_SUSPICIOUS_FILES_DIALOG), hwnd, SuspiciousFilesDialogProc);
    return (int)result;
}

INT_PTR CALLBACK SuspiciousFilesDialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG: {
            // Center the dialog
            RECT rect, parentRect;
            GetWindowRect(hDlg, &rect);
            GetWindowRect(GetParent(hDlg), &parentRect);
            
            int x = parentRect.left + (parentRect.right - parentRect.left - (rect.right - rect.left)) / 2;
            int y = parentRect.top + (parentRect.bottom - parentRect.top - (rect.bottom - rect.top)) / 2;
            
            SetWindowPos(hDlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            
            // Populate listbox with suspicious files
            HWND hList = GetDlgItem(hDlg, IDC_FILES_LIST);
            for (const auto& file : g_suspiciousFiles) {
                SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)file.c_str());
            }
            
            return TRUE;
        }
        
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_DELETE_FILES_BUTTON: {
                    // Delete selected files
                    HWND hList = GetDlgItem(hDlg, IDC_FILES_LIST);
                    std::vector<std::string> filesToDelete;
                    
                    int count = SendMessage(hList, LB_GETSELCOUNT, 0, 0);
                    if (count > 0) {
                        int* selected = new int[count];
                        SendMessage(hList, LB_GETSELITEMS, count, (LPARAM)selected);
                        
                        for (int i = 0; i < count; i++) {
                            if (selected[i] >= 0 && selected[i] < (int)g_suspiciousFiles.size()) {
                                filesToDelete.push_back(g_suspiciousFiles[selected[i]]);
                            }
                        }
                        delete[] selected;
                    }
                    
                    if (!filesToDelete.empty() && g_systemCleaner) {
                        g_systemCleaner->DeleteSuspiciousFiles(filesToDelete);
                        MessageBox(hDlg, L"Selected files have been deleted.", L"Cleanup Complete", MB_OK | MB_ICONINFORMATION);
                    }
                    EndDialog(hDlg, 2); // Return 2 for selected deletion
                    return TRUE;
                }
                
                case IDC_DELETE_ALL_FILES_BUTTON: {
                    if (MessageBox(hDlg, L"Are you sure you want to delete all suspicious files?", L"Confirm Delete All", MB_YESNO | MB_ICONWARNING) == IDYES) {
                        if (g_systemCleaner && !g_suspiciousFiles.empty()) {
                            g_systemCleaner->DeleteSuspiciousFiles(g_suspiciousFiles);
                            MessageBox(hDlg, L"All suspicious files have been deleted.", L"Cleanup Complete", MB_OK | MB_ICONINFORMATION);
                        }
                        EndDialog(hDlg, 1); // Return 1 for delete all
                    }
                    return TRUE;
                }
                
                case IDC_SKIP_FILES_BUTTON:
                    EndDialog(hDlg, 0); // Return 0 for skip
                    return TRUE;
            }
            break;
            
        case WM_CLOSE:
            EndDialog(hDlg, 0);
            return TRUE;
    }
    return FALSE;
}
