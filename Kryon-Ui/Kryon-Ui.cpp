
#include "framework.h"
#include "Kryon-Ui.h"

const int MODULE_COUNT = 4;

const wchar_t* modules[] = {
    L"CPS Counter",
    L"Durability Display",
    L"Inventory Status",
    L"FPS Display"
};


bool enabled[MODULE_COUNT] = {};
bool menuOpen = true;
int currentFPS = 0;
int frameCount = 0;
ULONGLONG lastFPSTime = 0;
int currentCPS = 0;
int clickCount = 0;
ULONGLONG lastCPSTime = 0;
int hoverModule = -1;
int selectedTab = 1;
int scrollOffset = 0;

void DrawText(HDC hdc, int x, int y, const wchar_t* value)
{
    TextOutW(hdc, x, y, value, lstrlenW(value));
}

void DrawCard(HDC hdc, int x, int y, int index)
{
    RECT card = { x, y, x + 790, y + 52 };

    HBRUSH brush = CreateSolidBrush(RGB(19, 19, 19));
    FillRect(hdc, &card, brush);
    DeleteObject(brush);

    HPEN pen = CreatePen(PS_SOLID, 1, RGB(55, 55, 55));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(
        hdc, GetStockObject(NULL_BRUSH));

    Rectangle(hdc, x, y, x + 790, y + 52);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);

    SetTextColor(hdc, RGB(245, 245, 245));
    DrawText(hdc, x + 18, y + 8, modules[index]);

    SetTextColor(hdc,
        enabled[index] ? RGB(255, 255, 255) : RGB(125, 125, 125));

    DrawText(hdc, x + 18, y + 30,
        enabled[index] ? L"ON" : L"OFF");

    RECT toggle = { x + 735, y + 15, x + 770, y + 37 };

    HBRUSH toggleBrush = CreateSolidBrush(
        enabled[index] ? RGB(235, 235, 235) : RGB(55, 55, 55));

    FillRect(hdc, &toggle, toggleBrush);
    DeleteObject(toggleBrush);
}

LRESULT CALLBACK WndProc(
    HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static int hoverModule = -1;
    switch (message)
    {
    case WM_CREATE:
        SetTimer(hWnd, 1, 16, nullptr);
        return 0;
    case WM_KEYDOWN:
        if (wParam == 'L')
        {
            menuOpen = !menuOpen;
            InvalidateRect(hWnd, nullptr, TRUE);
        }
        return 0;

    case WM_MOUSEWHEEL:
        if (menuOpen && selectedTab == 1)
        {
            scrollOffset -= GET_WHEEL_DELTA_WPARAM(wParam) / 120 * 55;

            if (scrollOffset < 0)
                scrollOffset = 0;

            if (scrollOffset > 210)
                scrollOffset = 210;

            InvalidateRect(hWnd, nullptr, TRUE);
        }
        return 0;

    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        if (enabled[1])
            clickCount++;

        if (!menuOpen)
            return 0;

        // Category navigation
        if (y >= 105 && y <= 145)
        {
            if (x >= 35 && x < 165) selectedTab = 0;
            else if (x >= 165 && x < 295) selectedTab = 1;
            else if (x >= 295 && x < 425) selectedTab = 2;
            else if (x >= 425 && x < 555) selectedTab = 3;

            scrollOffset = 0;
            InvalidateRect(hWnd, nullptr, TRUE);
            return 0;
        }

        // Utility module list
        if (selectedTab == 1 && y >= 165 && y <= 600)
        {
            int row = (y - 175 + scrollOffset) / 58;
            int index = row;

            int cardX = 35;
            int cardY = 175 + row * 58 - scrollOffset;

            if (index >= 0 && index < MODULE_COUNT &&
                x >= cardX && x <= cardX + 790 &&
                y >= cardY && y <= cardY + 52)
            {
                enabled[index] = !enabled[index];
                InvalidateRect(hWnd, nullptr, TRUE);
            }
        }

        return 0;
    }
    case WM_TIMER:
    {
        ULONGLONG now = GetTickCount64();

        if (now - lastCPSTime >= 1000)
        {
            currentCPS = clickCount;
            clickCount = 0;
            lastCPSTime = now;
        }

        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;
    }
    
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        frameCount++;

        ULONGLONG now = GetTickCount64();

        if (now - lastFPSTime >= 1000)
        {
            currentFPS = frameCount;
            frameCount = 0;
            lastFPSTime = now;
        }
        RECT client;
        GetClientRect(hWnd, &client);

        HBRUSH background = CreateSolidBrush(RGB(9, 9, 9));
        FillRect(hdc, &client, background);
        DeleteObject(background);

        SetBkMode(hdc, TRANSPARENT);
        if (enabled[0])
        {
            wchar_t fpsText[32];
            swprintf_s(fpsText, L"FPS: %d", currentFPS);

            SetTextColor(hdc, RGB(100, 200, 255));
            TextOutW(hdc, 20, 20, fpsText, (int)wcslen(fpsText));
        }
        if (enabled[1])
        {
            wchar_t cpsText[32];
            swprintf_s(cpsText, L"CPS: %d", currentCPS);

            SetTextColor(hdc, RGB(100, 200, 255));
            TextOutW(hdc, 20, 45, cpsText, (int)wcslen(cpsText));
        }

        HFONT titleFont = CreateFontW(
            32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH, L"Segoe UI");

        HFONT normalFont = CreateFontW(
            15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH, L"Segoe UI");

        HFONT oldFont = (HFONT)SelectObject(hdc, titleFont);

        if (menuOpen)
        {
            SetTextColor(hdc, RGB(255, 255, 255));
            DrawText(hdc, 35, 25, L"KRYON");

            SelectObject(hdc, normalFont);
            SetTextColor(hdc, RGB(120, 120, 120));
            DrawText(hdc, 38, 65, L"BEDROCK CLIENT");

            const wchar_t* tabs[] = {
                L"VISUALS", L"UTILITY", L"PLAYER", L"SETTINGS"
            };

            for (int i = 0; i < 4; i++)
            {
                SetTextColor(hdc,
                    selectedTab == i
                    ? RGB(255, 255, 255)
                    : RGB(120, 120, 120));

                DrawText(hdc, 40 + i * 130, 115, tabs[i]);
            }

            if (selectedTab == 1)
            {
                SetTextColor(hdc, RGB(240, 240, 240));
                DrawText(hdc, 40, 155, L"UTILITY MODULES");

                // Clip drawing to module area
                int savedDC = SaveDC(hdc);

                IntersectClipRect(hdc, 30, 170, 870, 605);

                for (int i = 0; i < MODULE_COUNT; i++)
                {
                    int column = 0;
                    int row = i;
                  

					int x = 35;
                    int y = 175 + row * 58 - scrollOffset;

                    DrawCard(hdc, x, y, i);
                }

                RestoreDC(hdc, savedDC);
            }
            else
            {
                SetTextColor(hdc, RGB(160, 160, 160));
                DrawText(hdc, 40, 190,
                    L"More modules coming soon.");
            }

            SetTextColor(hdc, RGB(110, 110, 110));
            DrawText(hdc, 35, 625,
                L"SCROLL TO VIEW MODULES  /  PRESS L TO HIDE");
        }
        else
        {
            SetTextColor(hdc, RGB(255, 255, 255));
            DrawText(hdc, 20, 20, L"KRYON - PRESS L");
        }

        SelectObject(hdc, oldFont);
        DeleteObject(titleFont);
        DeleteObject(normalFont);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    const wchar_t CLASS_NAME[] = L"KRYONWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hWnd = CreateWindowExW(
        0, CLASS_NAME, L"KRYON UI",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        900, 700,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
        return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg = {};

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
