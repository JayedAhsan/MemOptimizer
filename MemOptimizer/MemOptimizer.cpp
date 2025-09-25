// MIT License
//
// Copyright (c) 2025 Jayed Ahsan Saad
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
#include "framework.h"
#include "MemOptimizer.h"
#include <windows.h>
#include <string>
#include <TlHelp32.h>
#include <psapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <dwmapi.h> 
#include <windowsx.h> 
#include <shellapi.h>  

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "dwmapi.lib")

using namespace Gdiplus;


#define MAX_LOADSTRING 100
#define M_PI 3.14159265358979323846
#define TITLE_BAR_HEIGHT 32
#define WINDOW_WIDTH 260
#define WINDOW_HEIGHT 240




#define IDC_BUTTON_OPTIMIZE 1007
#define IDC_TIMER 1008
#define IDC_BUTTON_CLOSE 1009
#define IDC_BUTTON_ABOUT 1010
#define IDC_BUTTON_PIN 1011 


HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];
HWND hLabelTotal, hLabelUsed, hLabelFree;
HWND hValueTotal, hValueUsed, hValueFree;
HWND hButtonOptimize, hButtonClose, hButtonAbout, hButtonPin; 
ULONG_PTR gdiplusToken;
int g_memoryLoadPercent = 0;
std::wstring g_totalStr, g_usedStr, g_freeStr;
bool g_isTopmost = false; // topmost_tracker


// theme accents
const Color C_BACKGROUND(255, 32, 32, 40);
const Color C_BORDER(255, 120, 80, 215);
const Color C_TEXT(255, 240, 240, 240);
const Color C_BTN_OPTIMIZE(255, 58, 58, 58);
const Color C_BTN_OPTIMIZE_HOVER(255, 65, 66, 67);
const Color C_BTN_CLOSE_NORMAL(255, 32, 32, 40);
const Color C_BTN_CLOSE_HOVER(255, 232, 17, 35);
const Color C_BTN_ABOUT_NORMAL(255, 32, 32, 40);
const Color C_BTN_ABOUT_HOVER(255, 65, 65, 75);
const Color C_BTN_PIN_NORMAL(255, 32, 32, 40); 
const Color C_BTN_PIN_HOVER(255, 65, 65, 75); 



class MemoryOptimizer {
public:
    static MEMORYSTATUSEX GetSystemMemoryInfo() {
        MEMORYSTATUSEX statex;
        statex.dwLength = sizeof(statex);
        GlobalMemoryStatusEx(&statex);
        return statex;
    }

    static bool OptimizeMemory() {
        EmptyAllProcessWorkingSets();
        return true;
    }

private:
    static void EmptyAllProcessWorkingSets() {
        HANDLE hProcessSnap;
        PROCESSENTRY32 pe32;

        hProcessSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hProcessSnap == INVALID_HANDLE_VALUE) return;

        pe32.dwSize = sizeof(PROCESSENTRY32);

        if (!Process32First(hProcessSnap, &pe32)) {
            CloseHandle(hProcessSnap);
            return;
        }

        do {
            HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_SET_QUOTA, FALSE, pe32.th32ProcessID);
            if (hProcess != NULL) {
                EmptyWorkingSet(hProcess);
                CloseHandle(hProcess);
            }
        } while (Process32Next(hProcessSnap, &pe32));

        CloseHandle(hProcessSnap);
    }
};


ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);
void UpdateMemoryLabels(HWND hWnd);
void CreateRoundedRectPath(GraphicsPath* path, RectF rect, REAL radius);
void DrawRoundedRectangle(Gdiplus::Graphics* g, Gdiplus::RectF rect, Gdiplus::Color color, Gdiplus::REAL radius);
void DrawGauge(Gdiplus::Graphics* g, Gdiplus::RectF rect, int percentage);
void DrawCloseButton(LPDRAWITEMSTRUCT lpdis);
void DrawAboutButton(LPDRAWITEMSTRUCT lpdis);
void DrawPinButton(LPDRAWITEMSTRUCT lpdis); 



int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MEMOPT, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow)) {
        return FALSE;
    }

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance) {
    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MEMOPT));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = CreateSolidBrush(RGB(32, 32, 40));
    wcex.lpszMenuName = nullptr;
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
    hInst = hInstance;

    RECT rcWork;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &rcWork, 0);
    int x = rcWork.right - WINDOW_WIDTH;
    int y = rcWork.bottom - WINDOW_HEIGHT;

    HWND hWnd = CreateWindowExW(WS_EX_LAYERED, szWindowClass, szTitle, WS_POPUP | WS_VISIBLE,
        x, y, WINDOW_WIDTH, WINDOW_HEIGHT, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd) {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    SetTimer(hWnd, IDC_TIMER, 500, NULL);
    return TRUE;
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
    {


        hButtonOptimize = CreateWindowW(L"BUTTON", L"Optimize", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, 130, 150 + TITLE_BAR_HEIGHT, 110, 40, hWnd, (HMENU)IDC_BUTTON_OPTIMIZE, hInst, NULL);
        hButtonClose = CreateWindowW(L"BUTTON", L"X", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, WINDOW_WIDTH - 32, 0, 32, TITLE_BAR_HEIGHT, hWnd, (HMENU)IDC_BUTTON_CLOSE, hInst, NULL);
        hButtonAbout = CreateWindowW(L"BUTTON", L"...", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, WINDOW_WIDTH - 64, 0, 32, TITLE_BAR_HEIGHT, hWnd, (HMENU)IDC_BUTTON_ABOUT, hInst, NULL);
        hButtonPin = CreateWindowW(L"BUTTON", L"P", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, WINDOW_WIDTH - 96, 0, 32, TITLE_BAR_HEIGHT, hWnd, (HMENU)IDC_BUTTON_PIN, hInst, NULL); // pin-unipi

        UpdateMemoryLabels(hWnd); // avoiding STATIC to prevent see through labels
    }
    break;
    case WM_LBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };

        auto CheckAndClick = [&](HWND hButton) {
            RECT rcButton;
            GetWindowRect(hButton, &rcButton);
            MapWindowPoints(HWND_DESKTOP, hWnd, (POINT*)&rcButton, 2);
            if (PtInRect(&rcButton, pt)) {
                SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hButton), BN_CLICKED), (LPARAM)hButton);
                return true;
            }
            return false;
            };

        if (CheckAndClick(hButtonOptimize)) break;
        if (CheckAndClick(hButtonClose)) break;
        if (CheckAndClick(hButtonAbout)) break;
        if (CheckAndClick(hButtonPin)) break; // pin button click
    }
    break;
    case WM_NCHITTEST:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hWnd, &pt);

        if (pt.y < TITLE_BAR_HEIGHT) {
            if (pt.x >= (WINDOW_WIDTH - 96)) { // hittest area
                return HTCLIENT;
            }
            return HTCAPTION;
        }
        return HTCLIENT;
    }
    break;
    case WM_TIMER:
        if (wParam == IDC_TIMER) {
            UpdateMemoryLabels(hWnd);
        }
        break;

    case WM_DRAWITEM:
    {
        LPDRAWITEMSTRUCT lpdis = (LPDRAWITEMSTRUCT)lParam;
        if (lpdis->CtlID == IDC_BUTTON_OPTIMIZE) {
            Graphics graphics(lpdis->hDC);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            RectF rect((REAL)lpdis->rcItem.left, (REAL)lpdis->rcItem.top, (REAL)(lpdis->rcItem.right - lpdis->rcItem.left), (REAL)(lpdis->rcItem.bottom - lpdis->rcItem.top));

            Color bodyColor = (lpdis->itemState & ODS_SELECTED) ? C_BTN_OPTIMIZE_HOVER : C_BTN_OPTIMIZE;
            DrawRoundedRectangle(&graphics, rect, bodyColor, 6.0f);

            WCHAR buttonText[32];
            GetWindowTextW(lpdis->hwndItem, buttonText, 32);
            FontFamily fontFamily(L"Segoe UI");
            Font font(&fontFamily, 11.0f, FontStyleRegular, UnitPoint);
            SolidBrush textBrush(Color(255, 255, 255, 255));
            StringFormat stringFormat;
            stringFormat.SetAlignment(StringAlignmentCenter);
            stringFormat.SetLineAlignment(StringAlignmentCenter);
            graphics.DrawString(buttonText, -1, &font, rect, &stringFormat, &textBrush);
            return TRUE;
        }
        if (lpdis->CtlID == IDC_BUTTON_PIN) { 
            DrawPinButton(lpdis);
            return TRUE;
        }
        if (lpdis->CtlID == IDC_BUTTON_ABOUT) {
            DrawAboutButton(lpdis);
            return TRUE;
        }
        if (lpdis->CtlID == IDC_BUTTON_CLOSE) {
            DrawCloseButton(lpdis);
            return TRUE;
        }
    }
    break;
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId) {
        case IDC_BUTTON_OPTIMIZE:
            if (MemoryOptimizer::OptimizeMemory()) {
                MessageBox(hWnd, L"Optimized...", L"Optimization Complete", MB_OK | MB_ICONINFORMATION);
            }
            else {
                MessageBox(hWnd, L"Something went wrong.", L"Error", MB_OK | MB_ICONERROR);
            }
            UpdateMemoryLabels(hWnd);
            break;
        case IDC_BUTTON_ABOUT:

            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            ShellExecuteW(NULL, L"open", L"https://codepotro.com/?src=mem_opt", NULL, NULL, SW_SHOWNORMAL);

            break;
        case IDC_BUTTON_PIN: 
            g_isTopmost = !g_isTopmost; 
            SetWindowPos(hWnd,
                g_isTopmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE);
            InvalidateRect(hButtonPin, NULL, TRUE); 
            break;
        case IDC_BUTTON_CLOSE:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rc;
        GetClientRect(hWnd, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;

        HDC hdcMem = CreateCompatibleDC(hdc);

        BITMAPINFO bmi;
        ZeroMemory(&bmi, sizeof(BITMAPINFO));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = -height;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* pBits = nullptr;
        HBITMAP hbm = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);


        if (hbm)
        {

            HGDIOBJ hOldBitmap = SelectObject(hdcMem, hbm);
            Graphics graphics(hdcMem);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            graphics.Clear(Color(0, 0, 0, 0));


            REAL cornerRadius = 8.0f;
            REAL penWidth = 1.5f;
            RectF rectF(0, 0, (REAL)width, (REAL)height);
            rectF.Inflate(-penWidth / 2, -penWidth / 2);

            GraphicsPath path;
            CreateRoundedRectPath(&path, rectF, cornerRadius);

            SolidBrush backBrush(C_BACKGROUND);
            graphics.FillPath(&backBrush, &path);
            Pen borderPen(C_BORDER, penWidth);
            graphics.DrawPath(&borderPen, &path);

            FontFamily fontFamily(L"Segoe UI");
            SolidBrush textBrush(C_TEXT);


            Font titleFont(&fontFamily, 10.0f, FontStyleRegular, UnitPoint);
            StringFormat titleFormat;
            titleFormat.SetAlignment(StringAlignmentNear);
            titleFormat.SetLineAlignment(StringAlignmentCenter);
            RectF titleRect(12, 0, 200, TITLE_BAR_HEIGHT);
            graphics.DrawString(szTitle, -1, &titleFont, titleRect, &titleFormat, &textBrush);


            RectF gaugeRect(10, 30 + TITLE_BAR_HEIGHT, 110, 110);
            DrawGauge(&graphics, gaugeRect, g_memoryLoadPercent);


            Font labelFont(&fontFamily, 9.0f, FontStyleRegular, UnitPoint);
            StringFormat labelFormat;
            labelFormat.SetAlignment(StringAlignmentNear);

            graphics.DrawString(L"Total:", -1, &labelFont, PointF(130, 50 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);
            graphics.DrawString(L"Used:", -1, &labelFont, PointF(130, 70 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);
            graphics.DrawString(L"Free:", -1, &labelFont, PointF(130, 90 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);


            graphics.DrawString(g_totalStr.c_str(), -1, &labelFont, PointF(190, 50 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);
            graphics.DrawString(g_usedStr.c_str(), -1, &labelFont, PointF(190, 70 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);
            graphics.DrawString(g_freeStr.c_str(), -1, &labelFont, PointF(190, 90 + TITLE_BAR_HEIGHT), &labelFormat, &textBrush);


            auto PaintChild = [&](HWND hChild) {
                RECT rcChild;
                GetWindowRect(hChild, &rcChild);
                MapWindowPoints(HWND_DESKTOP, hWnd, (POINT*)&rcChild, 2);

                int savedDC = SaveDC(hdcMem);
                SetViewportOrgEx(hdcMem, rcChild.left, rcChild.top, NULL);
                SendMessage(hChild, WM_PRINTCLIENT, (WPARAM)hdcMem, (LPARAM)(PRF_CLIENT | PRF_CHILDREN));
                RestoreDC(hdcMem, savedDC);
                };

            PaintChild(hButtonOptimize);
            PaintChild(hButtonClose);
            PaintChild(hButtonAbout);
            PaintChild(hButtonPin); 

            // update layeredwin
            POINT ptSrc = { 0, 0 };
            RECT rcWindow;
            GetWindowRect(hWnd, &rcWindow);
            POINT ptDst = { rcWindow.left, rcWindow.top };
            SIZE szWindow = { width, height };
            BLENDFUNCTION blend = { 0 };
            blend.BlendOp = AC_SRC_OVER;
            blend.SourceConstantAlpha = 255;
            blend.AlphaFormat = AC_SRC_ALPHA;

            UpdateLayeredWindow(hWnd, GetDC(NULL), &ptDst, &szWindow, hdcMem, &ptSrc, 0, &blend, ULW_ALPHA);

            SelectObject(hdcMem, hOldBitmap);
            DeleteObject(hbm);
            DeleteDC(hdcMem);
        }
        EndPaint(hWnd, &ps);
    }
    break;
    case WM_DESTROY:
        KillTimer(hWnd, IDC_TIMER);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

auto format_to_user = [](double value) {
    std::wostringstream woss;
    woss << std::fixed << std::setprecision(1) << value << L" GB";
    return woss.str();
    };

void UpdateMemoryLabels(HWND hWnd) {
    MEMORYSTATUSEX memInfo = MemoryOptimizer::GetSystemMemoryInfo();
    g_memoryLoadPercent = memInfo.dwMemoryLoad;

    double totalPhys = static_cast<double>(memInfo.ullTotalPhys) / (1024.0 * 1024 * 1024);
    double availPhys = static_cast<double>(memInfo.ullAvailPhys) / (1024.0 * 1024 * 1024);
    double usedPhys = totalPhys - availPhys;


    g_totalStr = format_to_user(totalPhys);
    g_usedStr = format_to_user(usedPhys);
    g_freeStr = format_to_user(availPhys);


    InvalidateRect(hWnd, NULL, FALSE);
}

void CreateRoundedRectPath(GraphicsPath* path, RectF rect, REAL radius) {
    if (radius > rect.Width / 2)  radius = rect.Width / 2;
    if (radius > rect.Height / 2) radius = rect.Height / 2;
    REAL diameter = radius * 2;
    path->AddArc(rect.X, rect.Y, diameter, diameter, 180, 90);
    path->AddArc(rect.GetRight() - diameter, rect.Y, diameter, diameter, 270, 90);
    path->AddArc(rect.GetRight() - diameter, rect.GetBottom() - diameter, diameter, diameter, 0, 90);
    path->AddArc(rect.X, rect.GetBottom() - diameter, diameter, diameter, 90, 90);
    path->CloseFigure();
}


void DrawRoundedRectangle(Gdiplus::Graphics* g, Gdiplus::RectF rect, Gdiplus::Color color, Gdiplus::REAL radius) {
    g->SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath path;
    CreateRoundedRectPath(&path, rect, radius);
    SolidBrush brush(color);
    g->FillPath(&brush, &path);
}

void DrawGauge(Gdiplus::Graphics* g, Gdiplus::RectF rect, int percentage) {
    g->SetSmoothingMode(SmoothingModeAntiAlias);

    PointF center(rect.X + rect.Width / 2, rect.Y + rect.Height / 2);
    REAL radius = min(rect.Width / 2, rect.Height / 2) - 10;

    Pen backPen(Color(70, 70, 80), 8);
    g->DrawArc(&backPen, center.X - radius, center.Y - radius, radius * 2, radius * 2, 135, 270);

    Color foreColor;
    if (percentage < 50) foreColor.SetFromCOLORREF(RGB(0, 180, 0));
    else if (percentage < 80) foreColor.SetFromCOLORREF(RGB(255, 180, 0));
    else foreColor.SetFromCOLORREF(RGB(200, 0, 0));

    Pen forePen(foreColor, 8);
    REAL sweepAngle = (REAL)percentage / 100.0f * 270.0f;
    g->DrawArc(&forePen, center.X - radius, center.Y - radius, radius * 2, radius * 2, 135, sweepAngle);

    std::wstring text = std::to_wstring(percentage) + L"%";
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 12.0f, FontStyleRegular, UnitPoint);
    SolidBrush textBrush(C_TEXT);
    StringFormat stringFormat;
    stringFormat.SetAlignment(StringAlignmentCenter);
    stringFormat.SetLineAlignment(StringAlignmentCenter);
    g->DrawString(text.c_str(), -1, &font, center, &stringFormat, &textBrush);
}


void DrawCloseButton(LPDRAWITEMSTRUCT lpdis) {
    Graphics graphics(lpdis->hDC);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    TRACKMOUSEEVENT tme;
    tme.cbSize = sizeof(TRACKMOUSEEVENT);
    tme.dwFlags = TME_HOVER | TME_LEAVE;
    tme.hwndTrack = lpdis->hwndItem;
    tme.dwHoverTime = 1;
    TrackMouseEvent(&tme);

    Color bgColor = C_BTN_CLOSE_NORMAL;
    if (lpdis->itemState & ODS_HOTLIGHT || lpdis->itemState & ODS_SELECTED) {
        bgColor = C_BTN_CLOSE_HOVER;
    }

    RectF buttonRect(0, 0, (REAL)(lpdis->rcItem.right - lpdis->rcItem.left), (REAL)(lpdis->rcItem.bottom - lpdis->rcItem.top));
    SolidBrush bgBrush(bgColor);


    if (bgColor.GetValue() == C_BTN_CLOSE_HOVER.GetValue())
    {

        GraphicsPath path;
        REAL radius = 11.0f;
        path.AddArc(buttonRect.GetRight() - (radius * 2), buttonRect.Y, radius * 2, radius * 2, 270, 90);
        path.AddLine(buttonRect.GetRight(), buttonRect.GetBottom(), buttonRect.X, buttonRect.GetBottom());
        path.AddLine(buttonRect.X, buttonRect.GetBottom(), buttonRect.X, buttonRect.Y);
        path.CloseFigure();
        graphics.FillPath(&bgBrush, &path);
    }


    Pen xPen(Color(255, 255, 255), 1.5f);
    int margin = 10;
    graphics.DrawLine(&xPen, margin, margin, (int)(buttonRect.Width - margin), (int)(buttonRect.Height - margin));
    graphics.DrawLine(&xPen, (int)(buttonRect.Width - margin), margin, margin, (int)(buttonRect.Height - margin));
}

void DrawAboutButton(LPDRAWITEMSTRUCT lpdis) {
    Graphics graphics(lpdis->hDC);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    TRACKMOUSEEVENT tme;
    tme.cbSize = sizeof(TRACKMOUSEEVENT);
    tme.dwFlags = TME_HOVER | TME_LEAVE;
    tme.hwndTrack = lpdis->hwndItem;
    tme.dwHoverTime = 1;
    TrackMouseEvent(&tme);

    Color bgColor = C_BTN_ABOUT_NORMAL;
    if (lpdis->itemState & ODS_HOTLIGHT || lpdis->itemState & ODS_SELECTED) {
        bgColor = C_BTN_ABOUT_HOVER;
    }

    RectF buttonRect(0, 0, (REAL)(lpdis->rcItem.right - lpdis->rcItem.left), (REAL)(lpdis->rcItem.bottom - lpdis->rcItem.top));
    SolidBrush bgBrush(bgColor);


    if (bgColor.GetValue() == C_BTN_ABOUT_HOVER.GetValue())
    {
        graphics.FillRectangle(&bgBrush, buttonRect);
    }

    SolidBrush dotBrush(Color(255, 255, 255));
    REAL centerX = buttonRect.Width / 2.0f;
    REAL centerY = buttonRect.Height / 2.0f;
    REAL dotRadius = 1.5f;
    REAL spacing = 5.0f;
    graphics.FillEllipse(&dotBrush, centerX - spacing - dotRadius, centerY - dotRadius, dotRadius * 2, dotRadius * 2);
    graphics.FillEllipse(&dotBrush, centerX - dotRadius, centerY - dotRadius, dotRadius * 2, dotRadius * 2);
    graphics.FillEllipse(&dotBrush, centerX + spacing - dotRadius, centerY - dotRadius, dotRadius * 2, dotRadius * 2);
}


void DrawPinButton(LPDRAWITEMSTRUCT lpdis) {
    Graphics graphics(lpdis->hDC);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

   
    TRACKMOUSEEVENT tme;
    tme.cbSize = sizeof(TRACKMOUSEEVENT);
    tme.dwFlags = TME_HOVER | TME_LEAVE;
    tme.hwndTrack = lpdis->hwndItem;
    tme.dwHoverTime = 1;
    TrackMouseEvent(&tme);

   
    Color bgColor = C_BTN_PIN_NORMAL;
    if (lpdis->itemState & ODS_HOTLIGHT || lpdis->itemState & ODS_SELECTED) {
        bgColor = C_BTN_PIN_HOVER;
    }
    RectF buttonRect(0, 0, (REAL)(lpdis->rcItem.right - lpdis->rcItem.left), (REAL)(lpdis->rcItem.bottom - lpdis->rcItem.top));
    SolidBrush bgBrush(bgColor);
    if (bgColor.GetValue() == C_BTN_PIN_HOVER.GetValue()) {
        graphics.FillRectangle(&bgBrush, buttonRect);
    }


    SolidBrush pinBrush(Color(255, 255, 255, 255));
    Pen pinPen(Color(255, 255, 255, 255), 1.0f);

    REAL centerX = buttonRect.Width / 2.0f;
    REAL centerY = buttonRect.Height / 2.0f;

  
    REAL headWidth = 8.0f;
    RectF headRect(centerX - headWidth / 2, centerY - 7.0f, headWidth, 4.0f);

  
    PointF p1(centerX, centerY - 3.0f);
    PointF p2(centerX, centerY + 5.0f);

    if (g_isTopmost) { // fill
        graphics.FillRectangle(&pinBrush, headRect);
        graphics.DrawLine(&pinPen, p1, p2);
        graphics.FillEllipse(&pinBrush, centerX - 1.0f, centerY + 5.0f, 2.0f, 2.0f); 
    }
    else { // outline
        graphics.DrawRectangle(&pinPen, headRect);
        graphics.DrawLine(&pinPen, p1, p2);
        graphics.DrawEllipse(&pinPen, centerX - 1.0f, centerY + 5.0f, 2.0f, 2.0f); 
    }
}


INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message) {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}