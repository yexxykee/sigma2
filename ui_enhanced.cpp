#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <math.h>
#include <vector>
#include <string>
#include <memory>
#include <chrono>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")

// Forward declarations
extern std::string GetHWID();
extern std::string GetAllHardwareIDs();
extern bool IsWindowsDefenderActive();
extern bool IsDeviceSecurityActive();
extern bool IsUACActive();
extern std::vector<std::string> GetRunningAntiCheats();

// Modern UI Manager with tabs
class ModernUIManager {
private:
    ID2D1Factory* m_pD2DFactory = nullptr;
    ID2D1HwndRenderTarget* m_pRenderTarget = nullptr;
    IDWriteFactory* m_pWriteFactory = nullptr;
    IDWriteTextFormat* m_pTextFormat = nullptr;
    ID2D1SolidColorBrush* m_pPinkBrush = nullptr;
    ID2D1SolidColorBrush* m_pWhiteBrush = nullptr;
    ID2D1SolidColorBrush* m_pDarkPinkBrush = nullptr;
    ID2D1LinearGradientBrush* m_pGradientBrush = nullptr;
    
    HWND m_hWnd;
    int m_width, m_height;
    
    // Animation variables
    float m_animationTime = 0.0f;
    float m_sheenOffset = 0.0f;
    bool m_isAnimating = false;
    std::chrono::steady_clock::time_point m_animationStart;
    
    // Cursor tracking for pink aura
    POINT m_cursorPos = {0, 0};
    float m_cursorAuraIntensity = 1.0f;
    
    // Active tab index
    int m_activeTab = 0;
    
    // Button states
    struct Button {
        float x, y, width, height;
        std::wstring text;
        bool isHovered = false;
        bool isPressed = false;
        float animationProgress = 0.0f;
        D2D1_COLOR_F color = D2D1::ColorF(1.0f, 0.75f, 0.8f, 0.8f);
    };
    
    std::vector<Button> m_buttons;
    
    // Overlay status
    enum class Status { Idle, Loading, Success };
    Status m_status = Status::Idle;
    std::wstring m_statusText = L"";
    D2D1_COLOR_F m_statusColor = D2D1::ColorF(1, 0.92f, 0.1f, 1);
    std::chrono::steady_clock::time_point m_statusStart;
    
    // Loading dots
    struct Dot {
        float offsetBottom;
        float offsetRight;
        float delay;
        float scale;
    };
    std::vector<Dot> m_dots;
    
public:
    ModernUIManager(HWND hwnd) : m_hWnd(hwnd) {
        Initialize();
        CreateButtons();
        CreateDots();
    }
    
    ~ModernUIManager() {
        Cleanup();
    }
    
    void Initialize() {
        // Initialize Direct2D
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_pD2DFactory);
        
        // Initialize DirectWrite
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(m_pWriteFactory), 
                          reinterpret_cast<IUnknown**>(&m_pWriteFactory));
        
        // Create text format
        m_pWriteFactory->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            16.0f,
            L"en-us",
            &m_pTextFormat
        );
        
        m_pTextFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        m_pTextFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        
        Resize();
    }
    
    void Cleanup() {
        if (m_pGradientBrush) m_pGradientBrush->Release();
        if (m_pDarkPinkBrush) m_pDarkPinkBrush->Release();
        if (m_pWhiteBrush) m_pWhiteBrush->Release();
        if (m_pPinkBrush) m_pPinkBrush->Release();
        if (m_pTextFormat) m_pTextFormat->Release();
        if (m_pWriteFactory) m_pWriteFactory->Release();
        if (m_pRenderTarget) m_pRenderTarget->Release();
        if (m_pD2DFactory) m_pD2DFactory->Release();
    }
    
    void Resize() {
        RECT rect;
        GetClientRect(m_hWnd, &rect);
        m_width = rect.right - rect.left;
        m_height = rect.bottom - rect.top;
        
        if (m_pRenderTarget) {
            m_pRenderTarget->Release();
            m_pRenderTarget = nullptr;
        }
        
        if (m_pD2DFactory) {
            D2D1_SIZE_U size = D2D1::SizeU(m_width, m_height);
            m_pD2DFactory->CreateHwndRenderTarget(
                D2D1::RenderTargetProperties(),
                D2D1::HwndRenderTargetProperties(m_hWnd, size),
                &m_pRenderTarget
            );
            
            if (m_pRenderTarget) {
                CreateBrushes();
            }
        }
    }
    
    void CreateBrushes() {
        if (!m_pRenderTarget) return;
        
        // Pink/purple color scheme
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.5f, 0.9f, 0.9f), &m_pPinkBrush);
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 1.0f), &m_pWhiteBrush);
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.8f, 0.3f, 0.7f, 1.0f), &m_pDarkPinkBrush);
        
        // Gradient brush
        ID2D1GradientStopCollection* pGradientStops = nullptr;
        D2D1_GRADIENT_STOP gradientStops[2];
        gradientStops[0].color = D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.9f);
        gradientStops[0].position = 0.0f;
        gradientStops[1].color = D2D1::ColorF(0.6f, 0.2f, 0.8f, 0.9f);
        gradientStops[1].position = 1.0f;
        
        m_pRenderTarget->CreateGradientStopCollection(
            gradientStops, 2, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &pGradientStops
        );
        
        m_pRenderTarget->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, 50)),
            pGradientStops, &m_pGradientBrush
        );
        
        pGradientStops->Release();
    }
    
    void CreateButtons() {
        m_buttons.clear();
        
        // Tab buttons
        m_buttons.push_back({50, 150, 120, 40, L"START", false, false, 0.0f});
        m_buttons.push_back({180, 150, 120, 40, L"CHECK HWID", false, false, 0.0f});
        m_buttons.push_back({310, 150, 120, 40, L"STATUS", false, false, 0.0f});
        m_buttons.push_back({440, 150, 120, 40, L"PRIVACY", false, false, 0.0f});
        
        // Top bar controls
        float topY = 10.0f;
        float smallW = 80.0f;
        float smallH = 30.0f;
        float leftX = (m_width / 6.0f) - smallW / 2.0f;
        float centerX = (m_width / 2.0f) - smallW / 2.0f;
        float rightX = (5.0f * m_width / 6.0f) - smallW / 2.0f;
        
        m_buttons.push_back({leftX, topY, smallW, smallH, L"SETTINGS", false, false, 0.0f});
        m_buttons.push_back({centerX, topY, smallW, smallH, L"X", false, false, 0.0f});
        m_buttons.push_back({rightX, topY, smallW, smallH, L"FEXIT", false, false, 0.0f});
    }
    
    void CreateDots() {
        m_dots.clear();
        struct Tmp { float b; float r; float d; float s; };
        Tmp tmp[16] = {
            {0.24f, -0.35f, -0.48f, 0.94f}, {0.16f, -0.06f, -0.40f, 0.96f},
            {0.08f, 0.23f, -0.32f, 0.98f}, {-0.01f, 0.51f, -0.24f, 0.94f},
            {0.38f, -0.175f, -0.40f, 0.90f}, {0.30f, 0.10f, -0.32f, 0.92f},
            {0.22f, 0.39f, -0.24f, 0.94f}, {0.14f, 0.67f, -0.16f, 0.96f},
            {0.53f, -0.008f, -0.32f, 0.86f}, {0.445f, 0.27f, -0.24f, 0.88f},
            {0.36f, 0.557f, -0.16f, 0.90f}, {0.287f, 0.843f, -0.08f, 0.92f},
            {0.668f, 0.15f, -0.24f, 0.82f}, {0.588f, 0.43f, -0.16f, 0.84f},
            {0.50f, 0.72f, -0.08f, 0.86f}, {0.42f, 1.00f, 0.0f, 0.88f}
        };
        for (auto& t : tmp) {
            m_dots.push_back({t.b, t.r, t.d, t.s});
        }
    }
    
    void UpdateAnimation() {
        static auto start = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start);
        float t = elapsed.count() / 1000.0f;
        
        m_animationTime = fmodf(t, 2.0f);
        if (m_animationTime > 1.0f) m_animationTime = 2.0f - m_animationTime;
        
        m_sheenOffset = fmodf(t * 120.0f, 400.0f);
        
        if (m_status == Status::Success) {
            auto alive = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_statusStart).count() / 1000.0f;
            if (alive > 3.0f) {
                m_status = Status::Idle;
                m_statusText.clear();
            }
        }
        
        // Update cursor position
        GetCursorPos(&m_cursorPos);
        ScreenToClient(m_hWnd, &m_cursorPos);
    }
    
    void StartAnimation() {
        m_isAnimating = true;
        m_animationStart = std::chrono::steady_clock::now();
    }
    
    void Render() {
        if (!m_pRenderTarget) return;
        
        m_pRenderTarget->BeginDraw();
        
        // Clear with black background
        m_pRenderTarget->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f));
        
        // Draw black background with liquid glass effect
        DrawBlackGlassBackground();
        
        // Draw pink cursor aura
        DrawCursorAura();
        
        // Draw tabs and content
        DrawTabs();
        DrawTabContent();
        
        // Draw buttons
        for (auto& button : m_buttons) {
            DrawButton(button);
        }
        
        // Draw title
        DrawTitle();
        
        // Overlay status
        if (m_status != Status::Idle) {
            DrawStatusOverlay();
        }
        
        m_pRenderTarget->EndDraw();
    }
    
    void DrawBlackGlassBackground() {
        // Black gradient background
        ID2D1GradientStopCollection* pGradientStops = nullptr;
        D2D1_GRADIENT_STOP gradientStops[3];
        gradientStops[0].color = D2D1::ColorF(0.05f, 0.05f, 0.05f, 1.0f);
        gradientStops[0].position = 0.0f;
        gradientStops[1].color = D2D1::ColorF(0.02f, 0.02f, 0.02f, 1.0f);
        gradientStops[1].position = 0.5f;
        gradientStops[2].color = D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f);
        gradientStops[2].position = 1.0f;
        
        m_pRenderTarget->CreateGradientStopCollection(
            gradientStops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &pGradientStops
        );
        
        ID2D1LinearGradientBrush* pBackgroundBrush = nullptr;
        m_pRenderTarget->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, m_height)),
            pGradientStops, &pBackgroundBrush
        );
        
        m_pRenderTarget->FillRectangle(D2D1::RectF(0, 0, m_width, m_height), pBackgroundBrush);
        
        // Glass layers
        ID2D1SolidColorBrush* pGlassBrush1 = nullptr;
        ID2D1SolidColorBrush* pGlassBrush2 = nullptr;
        
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.05f), &pGlassBrush1);
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.5f, 0.9f, 0.1f), &pGlassBrush2);
        
        D2D1_ROUNDED_RECT glassRect1 = D2D1::RoundedRect(D2D1::RectF(30, 30, m_width - 30, m_height - 30), 25, 25);
        D2D1_ROUNDED_RECT glassRect2 = D2D1::RoundedRect(D2D1::RectF(40, 40, m_width - 40, m_height - 40), 20, 20);
        
        m_pRenderTarget->FillRoundedRectangle(glassRect1, pGlassBrush1);
        m_pRenderTarget->FillRoundedRectangle(glassRect2, pGlassBrush2);
        m_pRenderTarget->DrawRoundedRectangle(glassRect2, m_pWhiteBrush, 1.0f);
        
        pGlassBrush1->Release();
        pGlassBrush2->Release();
        pBackgroundBrush->Release();
        pGradientStops->Release();
    }
    
    void DrawCursorAura() {
        // Draw pink radial aura around cursor
        float radius = 50.0f;
        
        ID2D1GradientStopCollection* pRadialStops = nullptr;
        D2D1_GRADIENT_STOP radialStops[3];
        radialStops[0].color = D2D1::ColorF(1.0f, 0.5f, 0.85f, 0.4f);
        radialStops[0].position = 0.0f;
        radialStops[1].color = D2D1::ColorF(0.9f, 0.4f, 0.75f, 0.2f);
        radialStops[1].position = 0.5f;
        radialStops[2].color = D2D1::ColorF(0.95f, 0.5f, 0.9f, 0.0f);
        radialStops[2].position = 1.0f;
        
        m_pRenderTarget->CreateGradientStopCollection(
            radialStops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &pRadialStops
        );
        
        ID2D1RadialGradientBrush* pAuraBrush = nullptr;
        D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES radialProps;
        radialProps.center = D2D1::Point2F((float)m_cursorPos.x, (float)m_cursorPos.y);
        radialProps.gradientOriginOffset = D2D1::Point2F(0, 0);
        radialProps.radiusX = radius;
        radialProps.radiusY = radius;
        
        m_pRenderTarget->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties(radialProps.center, D2D1::Point2F(0, 0), radius, radius),
            pRadialStops, &pAuraBrush
        );
        
        D2D1_ELLIPSE auraEllipse = D2D1::Ellipse(
            D2D1::Point2F((float)m_cursorPos.x, (float)m_cursorPos.y),
            radius, radius
        );
        
        m_pRenderTarget->FillEllipse(auraEllipse, pAuraBrush);
        
        pAuraBrush->Release();
        pRadialStops->Release();
    }
    
    void DrawTabs() {
        for (size_t i = 0; i < 4; i++) {
            if (i >= m_buttons.size()) break;
            Button& tab = m_buttons[i];
            
            // Highlight active tab
            bool isActive = (i == m_activeTab);
            
            ID2D1SolidColorBrush* pTabBrush = nullptr;
            if (isActive) {
                m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.6f), &pTabBrush);
            } else {
                m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.7f, 0.3f, 0.65f, 0.4f), &pTabBrush);
            }
            
            D2D1_ROUNDED_RECT tabRect = D2D1::RoundedRect(
                D2D1::RectF(tab.x, tab.y, tab.x + tab.width, tab.y + tab.height), 8, 8
            );
            
            m_pRenderTarget->FillRoundedRectangle(tabRect, pTabBrush);
            
            if (isActive) {
                m_pRenderTarget->DrawRoundedRectangle(tabRect, m_pWhiteBrush, 2.0f);
            }
            
            pTabBrush->Release();
        }
    }
    
    void DrawTabContent() {
        switch (m_activeTab) {
            case 0: // START tab
                DrawStartTab();
                break;
            case 1: // CHECK HWID tab
                DrawHWIDTab();
                break;
            case 2: // STATUS tab
                DrawStatusTab();
                break;
            case 3: // PRIVACY tab
                DrawPrivacyTab();
                break;
        }
    }
    
    void DrawStartTab() {
        // Draw action buttons
        DrawActionButton(300, 230, 200, 50, L"START CLEAN");
        DrawActionButton(300, 300, 200, 50, L"CUSTOM START");
        DrawActionButton(300, 370, 200, 50, L"DELETE XBOX");
    }
    
    void DrawActionButton(float x, float y, float w, float h, const std::wstring& text) {
        D2D1_ROUNDED_RECT buttonRect = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), 15, 15);
        
        ID2D1SolidColorBrush* pButtonBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.8f), &pButtonBrush);
        m_pRenderTarget->FillRoundedRectangle(buttonRect, pButtonBrush);
        
        ID2D1SolidColorBrush* pBorderBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.8f), &pBorderBrush);
        m_pRenderTarget->DrawRoundedRectangle(buttonRect, pBorderBrush, 2.0f);
        
        D2D1_RECT_F textRect = D2D1::RectF(x, y, x + w, y + h);
        m_pRenderTarget->DrawText(text.c_str(), (UINT32)text.length(), m_pTextFormat, textRect, m_pWhiteBrush);
        
        pButtonBrush->Release();
        pBorderBrush->Release();
    }
    
    void DrawHWIDTab() {
        IDWriteTextFormat* pContentFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            16.0f, L"en-us", &pContentFormat
        );
        
        std::string hwid = GetHWID();
        std::wstring hwidW(hwid.begin(), hwid.end());
        
        D2D1_RECT_F textRect = D2D1::RectF(50, 250, 750, 450);
        m_pRenderTarget->DrawText(
            hwidW.c_str(), (UINT32)hwidW.length(),
            pContentFormat, textRect, m_pWhiteBrush
        );
        
        // Draw copy button
        ID2D1SolidColorBrush* pCopyBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.8f), &pCopyBrush);
        
        D2D1_ROUNDED_RECT copyRect = D2D1::RoundedRect(D2D1::RectF(650, 400, 750, 440), 10, 10);
        m_pRenderTarget->FillRoundedRectangle(copyRect, pCopyBrush);
        m_pRenderTarget->DrawRoundedRectangle(copyRect, m_pWhiteBrush, 2.0f);
        
        IDWriteTextFormat* pButtonFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            14.0f, L"en-us", &pButtonFormat
        );
        pButtonFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        pButtonFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        
        D2D1_RECT_F buttonTextRect = D2D1::RectF(650, 400, 750, 440);
        m_pRenderTarget->DrawText(L"COPY", 4, pButtonFormat, buttonTextRect, m_pWhiteBrush);
        
        pCopyBrush->Release();
        pContentFormat->Release();
        pButtonFormat->Release();
    }
    
    void DrawStatusTab() {
        IDWriteTextFormat* pContentFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            12.0f, L"en-us", &pContentFormat
        );
        
        std::wstring statusText = L"System Status:\n\n";
        
        statusText += L"Windows Defender: " + std::wstring(IsWindowsDefenderActive() ? L"Active" : L"Inactive") + L"\n";
        statusText += L"Device Security: " + std::wstring(IsDeviceSecurityActive() ? L"Active" : L"Inactive") + L"\n";
        statusText += L"UAC: " + std::wstring(IsUACActive() ? L"Active" : L"Inactive") + L"\n\n";
        
        statusText += L"All Hardware IDs:\n";
        std::string hwIds = GetAllHardwareIDs();
        statusText += std::wstring(hwIds.begin(), hwIds.end()) + L"\n";
        
        statusText += L"Running Anti-Cheats:\n";
        auto anticheats = GetRunningAntiCheats();
        if (anticheats.empty()) {
            statusText += L"None detected";
        } else {
            for (const auto& ac : anticheats) {
                statusText += std::wstring(ac.begin(), ac.end()) + L"\n";
            }
        }
        
        D2D1_RECT_F textRect = D2D1::RectF(50, 200, 750, 550);
        m_pRenderTarget->DrawText(
            statusText.c_str(), (UINT32)statusText.length(),
            pContentFormat, textRect, m_pWhiteBrush
        );
        
        pContentFormat->Release();
    }
    
    void DrawPrivacyTab() {
        IDWriteTextFormat* pContentFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            14.0f, L"en-us", &pContentFormat
        );
        
        D2D1_RECT_F textRect = D2D1::RectF(50, 250, 750, 450);
        m_pRenderTarget->DrawText(
            L"Privacy Protector manipulates all HWIDs at kernel level.\nChanges persist until system restart.",
            100, pContentFormat, textRect, m_pWhiteBrush
        );
        
        pContentFormat->Release();
    }
    
    void DrawButton(Button& button) {
        float x = button.x;
        float y = button.y;
        
        if (button.isPressed) {
            x += 2.0f;
            y += 2.0f;
        }
        
        if (button.isHovered) {
            y += sinf(m_animationTime * 6.28f) * 3.0f;
        }
        
        D2D1_ROUNDED_RECT buttonRect = D2D1::RoundedRect(
            D2D1::RectF(x, y, x + button.width, y + button.height), 15, 15
        );
        
        ID2D1SolidColorBrush* pButtonGlass = nullptr;
        ID2D1SolidColorBrush* pButtonHighlight = nullptr;
        
        if (button.isPressed) {
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.8f, 0.3f, 0.75f, 0.95f), &pButtonGlass);
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.5f), &pButtonHighlight);
        } else if (button.isHovered) {
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.85f), &pButtonGlass);
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.95f, 0.6f, 0.9f, 0.6f), &pButtonHighlight);
        } else {
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.8f, 0.4f, 0.75f, 0.8f), &pButtonGlass);
            m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.9f, 0.5f, 0.85f, 0.4f), &pButtonHighlight);
        }
        
        m_pRenderTarget->FillRoundedRectangle(buttonRect, pButtonGlass);
        
        D2D1_ROUNDED_RECT highlightRect = D2D1::RoundedRect(
            D2D1::RectF(x + 2, y + 2, x + button.width - 2, y + button.height/2), 12, 12
        );
        m_pRenderTarget->FillRoundedRectangle(highlightRect, pButtonHighlight);
        
        ID2D1SolidColorBrush* pBorderBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, button.isHovered ? 1.0f : 0.8f), &pBorderBrush);
        m_pRenderTarget->DrawRoundedRectangle(buttonRect, pBorderBrush, 2.0f);
        
        D2D1_RECT_F textRect = D2D1::RectF(x, y, x + button.width, y + button.height);
        
        ID2D1SolidColorBrush* pShadowBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.5f), &pShadowBrush);
        D2D1_RECT_F shadowRect = D2D1::RectF(x + 1, y + 1, x + button.width + 1, y + button.height + 1);
        m_pRenderTarget->DrawText(button.text.c_str(), button.text.length(), m_pTextFormat, shadowRect, pShadowBrush);
        m_pRenderTarget->DrawText(button.text.c_str(), button.text.length(), m_pTextFormat, textRect, m_pWhiteBrush);
        
        // Liquid glass sheen
        ID2D1GradientStopCollection* pSheenStops = nullptr;
        D2D1_GRADIENT_STOP sheenStops[3];
        sheenStops[0].color = D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.0f);
        sheenStops[0].position = 0.0f;
        sheenStops[1].color = D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.3f);
        sheenStops[1].position = 0.5f;
        sheenStops[2].color = D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.0f);
        sheenStops[2].position = 1.0f;
        
        m_pRenderTarget->CreateGradientStopCollection(sheenStops, 3, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &pSheenStops);
        
        ID2D1LinearGradientBrush* pSheenBrush = nullptr;
        float sheenX = x - 100.0f + m_sheenOffset;
        m_pRenderTarget->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(sheenX, y), D2D1::Point2F(sheenX + 80.0f, y + button.height)),
            pSheenStops, &pSheenBrush
        );
        
        D2D1_ROUNDED_RECT sheenRect = D2D1::RoundedRect(
            D2D1::RectF(x + 1, y + 1, x + button.width - 1, y + button.height - 1), 14, 14
        );
        m_pRenderTarget->FillRoundedRectangle(sheenRect, pSheenBrush);
        
        pButtonGlass->Release();
        pButtonHighlight->Release();
        pBorderBrush->Release();
        pShadowBrush->Release();
        pSheenBrush->Release();
        pSheenStops->Release();
    }
    
    void DrawStatusOverlay() {
        ID2D1SolidColorBrush* pDim = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.7f), &pDim);
        m_pRenderTarget->FillRectangle(D2D1::RectF(0, 0, m_width, m_height), pDim);
        
        float panelW = 360.0f;
        float panelH = 160.0f;
        float px = (m_width - panelW) / 2.0f;
        float py = (m_height - panelH) / 2.0f;
        
        D2D1_ROUNDED_RECT panel = D2D1::RoundedRect(D2D1::RectF(px, py, px + panelW, py + panelH), 18, 18);
        
        ID2D1SolidColorBrush* pPanelGlass = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(0.1f, 0.05f, 0.1f, 0.95f), &pPanelGlass);
        m_pRenderTarget->FillRoundedRectangle(panel, pPanelGlass);
        m_pRenderTarget->DrawRoundedRectangle(panel, m_pWhiteBrush, 1.0f);
        
        IDWriteTextFormat* pMsgFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            16.0f, L"en-us", &pMsgFormat
        );
        pMsgFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        pMsgFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        
        ID2D1SolidColorBrush* pMsgBrush = nullptr;
        m_pRenderTarget->CreateSolidColorBrush(m_statusColor, &pMsgBrush);
        
        D2D1_RECT_F msgRect = D2D1::RectF(px, py + 20.0f, px + panelW, py + 60.0f);
        m_pRenderTarget->DrawText(m_statusText.c_str(), (UINT32)m_statusText.length(), pMsgFormat, msgRect, pMsgBrush);
        
        if (m_status == Status::Loading) {
            float boxSize = 60.0f;
            float bx = px + panelW - boxSize - 24.0f;
            float by = py + panelH - boxSize - 24.0f;
            
            for (size_t i = 0; i < m_dots.size(); ++i) {
                const Dot& d = m_dots[i];
                float speed = 1.5f;
                float localT = fmodf((float)fmax(0.0f, m_animationTime) + (d.delay + 2.0f), speed);
                float tt = localT / speed;
                float yOffset = (tt < 0.5f) ? (-120.0f * sinf(tt * 3.14159f)) : (120.0f * sinf((tt - 0.5f) * 3.14159f));
                
                float dotSize = boxSize * 0.1f * d.scale;
                float dx = bx + (boxSize * (1.0f - (d.offsetRight + 0.5f)));
                float dy = by + (boxSize * (1.0f - (d.offsetBottom + 0.5f)));
                
                D2D1_ELLIPSE ell = D2D1::Ellipse(D2D1::Point2F(dx, dy + yOffset * 0.2f), dotSize / 2.0f, dotSize / 2.0f);
                ID2D1SolidColorBrush* pDot = nullptr;
                m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(1.0f, 0.9f, 0.2f, 1.0f), &pDot);
                m_pRenderTarget->FillEllipse(ell, pDot);
                pDot->Release();
            }
        }
        
        pMsgBrush->Release();
        pMsgFormat->Release();
        pPanelGlass->Release();
        pDim->Release();
    }
    
public:
    void SetStatusLoading(const std::wstring& text) {
        m_status = Status::Loading;
        m_statusText = text;
        m_statusColor = D2D1::ColorF(1.0f, 0.9f, 0.2f, 1.0f);
        m_statusStart = std::chrono::steady_clock::now();
        StartAnimation();
    }
    
    void SetStatusSuccess(const std::wstring& text) {
        m_status = Status::Success;
        m_statusText = text;
        m_statusColor = D2D1::ColorF(0.3f, 1.0f, 0.4f, 1.0f);
        m_statusStart = std::chrono::steady_clock::now();
        StartAnimation();
    }
    
    void DrawTitle() {
        IDWriteTextFormat* pTitleFormat = nullptr;
        m_pWriteFactory->CreateTextFormat(
            L"Segoe UI Light", nullptr, DWRITE_FONT_WEIGHT_LIGHT,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            36.0f, L"en-us", &pTitleFormat
        );
        
        pTitleFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        pTitleFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        
        D2D1_RECT_F titleRect = D2D1::RectF(0, 60, m_width, 100);
        m_pRenderTarget->DrawText(L"Sigma Bypass", 12, pTitleFormat, titleRect, m_pWhiteBrush);
        
        pTitleFormat->Release();
    }
    
    void OnMouseMove(int x, int y) {
        for (auto& button : m_buttons) {
            bool wasHovered = button.isHovered;
            button.isHovered = (x >= button.x && x <= button.x + button.width && 
                               y >= button.y && y <= button.y + button.height);
            
            if (button.isHovered != wasHovered) {
                StartAnimation();
            }
        }
    }
    
    void OnMouseDown(int x, int y) {
        for (auto& button : m_buttons) {
            if (x >= button.x && x <= button.x + button.width && 
                y >= button.y && y <= button.y + button.height) {
                button.isPressed = true;
                
                // Handle tab switching
                for (size_t i = 0; i < 4; i++) {
                    if (&button == &m_buttons[i]) {
                        m_activeTab = (int)i;
                        break;
                    }
                }
                
                StartAnimation();
                break;
            }
        }
    }
    
    void OnMouseUp(int x, int y) {
        for (auto& button : m_buttons) {
            button.isPressed = false;
        }
    }
    
    int GetButtonAt(int x, int y) {
        for (size_t i = 0; i < m_buttons.size(); i++) {
            if (x >= m_buttons[i].x && x <= m_buttons[i].x + m_buttons[i].width && 
                y >= m_buttons[i].y && y <= m_buttons[i].y + m_buttons[i].height) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }
    
    int GetActiveTab() const { return m_activeTab; }
    void SetActiveTab(int tab) { m_activeTab = tab; }
    
    // Check if click is on action button and return its index
    int GetActionButtonAt(int x, int y) {
        if (m_activeTab != 0) return -1; // Only check on START tab
        
        // START CLEAN button
        if (x >= 300 && x <= 500 && y >= 230 && y <= 280) return 100;
        // CUSTOM START button
        if (x >= 300 && x <= 500 && y >= 300 && y <= 350) return 101;
        // DELETE XBOX button
        if (x >= 300 && x <= 500 && y >= 370 && y <= 420) return 102;
        
        return -1;
    }
};
