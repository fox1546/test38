// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include <stdlib.h>
#include <time.h>

#define MAX_LOADSTRING 100

#define CELL_SIZE 30
#define STATUS_BAR_HEIGHT 30
#define ID_TIMER_GAME 1001

enum GameState
{
    GAME_NOT_STARTED,
    GAME_PLAYING,
    GAME_WON,
    GAME_LOST
};

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

int g_nWidth = 9;
int g_nHeight = 9;
int g_nMines = 10;

int** g_pMineField = nullptr;
bool** g_pRevealed = nullptr;
bool** g_pFlagged = nullptr;
GameState g_gameState = GAME_NOT_STARTED;
int g_nRevealedCount = 0;
int g_nFlaggedCount = 0;
int g_nElapsedSeconds = 0;
HWND g_hMainWnd = nullptr;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    SettingsDlgProc(HWND, UINT, WPARAM, LPARAM);

void InitGame();
void FreeGame();
void GenerateMines(int nExcludeX, int nExcludeY);
int GetMineCount(int x, int y);
void RevealCell(int x, int y);
void DoubleClickReveal(int x, int y);
int CountFlaggedAround(int x, int y);
void CheckWin();
void GameOver(bool bWon);
void ResizeWindowToFit(HWND hWnd);
void DrawStatusBar(HDC hdc, int nClientWidth);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    srand((unsigned int)time(nullptr));

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    FreeGame();
    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_hMainWnd = hWnd;
    ResizeWindowToFit(hWnd);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

void ResizeWindowToFit(HWND hWnd)
{
    RECT rectClient;
    rectClient.left = 0;
    rectClient.top = 0;
    rectClient.right = g_nWidth * CELL_SIZE;
    rectClient.bottom = g_nHeight * CELL_SIZE + STATUS_BAR_HEIGHT;

    AdjustWindowRect(&rectClient, GetWindowLong(hWnd, GWL_STYLE), TRUE);

    int nWidth = rectClient.right - rectClient.left;
    int nHeight = rectClient.bottom - rectClient.top;

    SetWindowPos(hWnd, nullptr, 0, 0, nWidth, nHeight, SWP_NOMOVE | SWP_NOZORDER);
}

void InitGame()
{
    FreeGame();

    g_pMineField = new int* [g_nHeight];
    g_pRevealed = new bool* [g_nHeight];
    g_pFlagged = new bool* [g_nHeight];

    for (int i = 0; i < g_nHeight; i++)
    {
        g_pMineField[i] = new int[g_nWidth];
        g_pRevealed[i] = new bool[g_nWidth];
        g_pFlagged[i] = new bool[g_nWidth];

        for (int j = 0; j < g_nWidth; j++)
        {
            g_pMineField[i][j] = 0;
            g_pRevealed[i][j] = false;
            g_pFlagged[i][j] = false;
        }
    }

    g_gameState = GAME_PLAYING;
    g_nRevealedCount = 0;
    g_nFlaggedCount = 0;
    g_nElapsedSeconds = 0;

    if (g_hMainWnd)
    {
        KillTimer(g_hMainWnd, ID_TIMER_GAME);
    }
}

void FreeGame()
{
    if (g_hMainWnd)
    {
        KillTimer(g_hMainWnd, ID_TIMER_GAME);
    }

    if (g_pMineField)
    {
        for (int i = 0; i < g_nHeight; i++)
        {
            delete[] g_pMineField[i];
        }
        delete[] g_pMineField;
        g_pMineField = nullptr;
    }

    if (g_pRevealed)
    {
        for (int i = 0; i < g_nHeight; i++)
        {
            delete[] g_pRevealed[i];
        }
        delete[] g_pRevealed;
        g_pRevealed = nullptr;
    }

    if (g_pFlagged)
    {
        for (int i = 0; i < g_nHeight; i++)
        {
            delete[] g_pFlagged[i];
        }
        delete[] g_pFlagged;
        g_pFlagged = nullptr;
    }

    g_gameState = GAME_NOT_STARTED;
}

void GenerateMines(int nExcludeX, int nExcludeY)
{
    int nMinesPlaced = 0;

    while (nMinesPlaced < g_nMines)
    {
        int x = rand() % g_nWidth;
        int y = rand() % g_nHeight;

        if ((abs(x - nExcludeX) <= 1 && abs(y - nExcludeY) <= 1) ||
            g_pMineField[y][x] == -1)
        {
            continue;
        }

        g_pMineField[y][x] = -1;
        nMinesPlaced++;
    }

    for (int y = 0; y < g_nHeight; y++)
    {
        for (int x = 0; x < g_nWidth; x++)
        {
            if (g_pMineField[y][x] == -1)
                continue;

            int nCount = 0;
            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    int nx = x + dx;
                    int ny = y + dy;
                    if (nx >= 0 && nx < g_nWidth && ny >= 0 && ny < g_nHeight)
                    {
                        if (g_pMineField[ny][nx] == -1)
                            nCount++;
                    }
                }
            }
            g_pMineField[y][x] = nCount;
        }
    }
}

int GetMineCount(int x, int y)
{
    if (x < 0 || x >= g_nWidth || y < 0 || y >= g_nHeight)
        return 0;
    return g_pMineField[y][x];
}

void RevealCell(int x, int y)
{
    if (x < 0 || x >= g_nWidth || y < 0 || y >= g_nHeight)
        return;
    if (g_pRevealed[y][x] || g_pFlagged[y][x])
        return;

    g_pRevealed[y][x] = true;
    g_nRevealedCount++;

    if (g_pMineField[y][x] == 0)
    {
        for (int dy = -1; dy <= 1; dy++)
        {
            for (int dx = -1; dx <= 1; dx++)
            {
                if (dx != 0 || dy != 0)
                {
                    RevealCell(x + dx, y + dy);
                }
            }
        }
    }
}

int CountFlaggedAround(int x, int y)
{
    int nCount = 0;
    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < g_nWidth && ny >= 0 && ny < g_nHeight)
            {
                if (g_pFlagged[ny][nx])
                    nCount++;
            }
        }
    }
    return nCount;
}

void DoubleClickReveal(int x, int y)
{
    if (x < 0 || x >= g_nWidth || y < 0 || y >= g_nHeight)
        return;
    if (!g_pRevealed[y][x])
        return;

    int nValue = g_pMineField[y][x];
    if (nValue <= 0)
        return;

    int nFlagged = CountFlaggedAround(x, y);
    if (nFlagged != nValue)
        return;

    bool bHitMine = false;
    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < g_nWidth && ny >= 0 && ny < g_nHeight)
            {
                if (!g_pFlagged[ny][nx] && !g_pRevealed[ny][nx])
                {
                    if (g_pMineField[ny][nx] == -1)
                    {
                        bHitMine = true;
                    }
                }
            }
        }
    }

    if (bHitMine)
    {
        GameOver(false);
        InvalidateRect(g_hMainWnd, nullptr, TRUE);
        MessageBoxW(g_hMainWnd, L"游戏失败！踩到地雷了。", L"游戏结束", MB_OK | MB_ICONEXCLAMATION);
        return;
    }

    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < g_nWidth && ny >= 0 && ny < g_nHeight)
            {
                if (!g_pFlagged[ny][nx] && !g_pRevealed[ny][nx])
                {
                    RevealCell(nx, ny);
                }
            }
        }
    }

    InvalidateRect(g_hMainWnd, nullptr, TRUE);
    CheckWin();
    if (g_gameState == GAME_WON)
    {
        MessageBoxW(g_hMainWnd, L"恭喜你！游戏胜利！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
    }
}

void CheckWin()
{
    int nTotalCells = g_nWidth * g_nHeight;
    int nSafeCells = nTotalCells - g_nMines;

    if (g_nRevealedCount == nSafeCells)
    {
        GameOver(true);
    }
}

void GameOver(bool bWon)
{
    if (g_hMainWnd)
    {
        KillTimer(g_hMainWnd, ID_TIMER_GAME);
    }

    if (bWon)
    {
        g_gameState = GAME_WON;
    }
    else
    {
        g_gameState = GAME_LOST;
        for (int y = 0; y < g_nHeight; y++)
        {
            for (int x = 0; x < g_nWidth; x++)
            {
                if (g_pMineField[y][x] == -1)
                {
                    g_pRevealed[y][x] = true;
                }
            }
        }
    }
}

void DrawStatusBar(HDC hdc, int nClientWidth)
{
    RECT rectStatus;
    rectStatus.left = 0;
    rectStatus.top = 0;
    rectStatus.right = nClientWidth;
    rectStatus.bottom = STATUS_BAR_HEIGHT;

    FillRect(hdc, &rectStatus, (HBRUSH)GetSysColorBrush(COLOR_3DFACE));

    HPEN hPenDark = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DSHADOW));
    HPEN hPenLight = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DHILIGHT));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPenDark);

    MoveToEx(hdc, 0, STATUS_BAR_HEIGHT - 1, nullptr);
    LineTo(hdc, nClientWidth, STATUS_BAR_HEIGHT - 1);

    SelectObject(hdc, hPenLight);
    MoveToEx(hdc, 0, 0, nullptr);
    LineTo(hdc, nClientWidth, 0);

    SelectObject(hdc, hOldPen);
    DeleteObject(hPenDark);
    DeleteObject(hPenLight);

    int nRemaining = g_nMines - g_nFlaggedCount;
    if (nRemaining < 0) nRemaining = 0;

    WCHAR szTime[32];
    int nMinutes = g_nElapsedSeconds / 60;
    int nSeconds = g_nElapsedSeconds % 60;
    swprintf_s(szTime, L"时间: %02d:%02d", nMinutes, nSeconds);

    WCHAR szMines[64];
    swprintf_s(szMines, L"剩余地雷: %d / %d  (已标记: %d)", nRemaining, g_nMines, g_nFlaggedCount);

    SetBkColor(hdc, GetSysColor(COLOR_3DFACE));
    SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));

    SIZE sizeTime;
    GetTextExtentPoint32W(hdc, szTime, (int)wcslen(szTime), &sizeTime);
    TextOutW(hdc, 10, (STATUS_BAR_HEIGHT - sizeTime.cy) / 2, szTime, (int)wcslen(szTime));

    SIZE sizeMines;
    GetTextExtentPoint32W(hdc, szMines, (int)wcslen(szMines), &sizeMines);
    int nMinesX = (nClientWidth - sizeMines.cx) / 2;
    TextOutW(hdc, nMinesX, (STATUS_BAR_HEIGHT - sizeMines.cy) / 2, szMines, (int)wcslen(szMines));
}

void DrawCell(HDC hdc, int x, int y)
{
    RECT rect;
    rect.left = x * CELL_SIZE;
    rect.top = y * CELL_SIZE + STATUS_BAR_HEIGHT;
    rect.right = rect.left + CELL_SIZE;
    rect.bottom = rect.top + CELL_SIZE;

    bool bRevealed = g_pRevealed[y][x];
    bool bFlagged = g_pFlagged[y][x];
    int nValue = g_pMineField[y][x];

    if (bRevealed)
    {
        FillRect(hdc, &rect, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
        MoveToEx(hdc, rect.left, rect.top, nullptr);
        LineTo(hdc, rect.right, rect.top);
        LineTo(hdc, rect.right, rect.bottom);

        if (nValue == -1)
        {
            SetBkColor(hdc, RGB(192, 192, 192));
            SetTextColor(hdc, RGB(255, 0, 0));
            TextOutW(hdc, rect.left + 8, rect.top + 5, L"☻", 1);
        }
        else if (nValue > 0)
        {
            COLORREF colors[] = {
                RGB(0, 0, 255),
                RGB(0, 128, 0),
                RGB(255, 0, 0),
                RGB(0, 0, 128),
                RGB(128, 0, 0),
                RGB(0, 128, 128),
                RGB(0, 0, 0),
                RGB(128, 128, 128)
            };

            SetBkColor(hdc, RGB(192, 192, 192));
            SetTextColor(hdc, colors[nValue - 1]);

            WCHAR szNum[2];
            szNum[0] = (WCHAR)(L'0' + nValue);
            szNum[1] = L'\0';

            TextOutW(hdc, rect.left + 10, rect.top + 5, szNum, 1);
        }
    }
    else
    {
        FillRect(hdc, &rect, (HBRUSH)GetSysColorBrush(COLOR_3DFACE));

        HPEN hPenLight = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DHILIGHT));
        HPEN hPenDark = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DSHADOW));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPenLight);

        MoveToEx(hdc, rect.left, rect.bottom - 1, nullptr);
        LineTo(hdc, rect.left, rect.top);
        LineTo(hdc, rect.right - 1, rect.top);

        SelectObject(hdc, hPenDark);
        MoveToEx(hdc, rect.right - 1, rect.top, nullptr);
        LineTo(hdc, rect.right - 1, rect.bottom - 1);
        LineTo(hdc, rect.left, rect.bottom - 1);

        SelectObject(hdc, hOldPen);
        DeleteObject(hPenLight);
        DeleteObject(hPenDark);

        if (bFlagged)
        {
            SetBkColor(hdc, GetSysColor(COLOR_3DFACE));
            SetTextColor(hdc, RGB(255, 0, 0));
            
            HFONT hBoldFont = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"MS Shell Dlg");
            HFONT hOldFont = (HFONT)SelectObject(hdc, hBoldFont);

            TextOutW(hdc, rect.left + 8, rect.top + 5, L"▲", 1);

            SelectObject(hdc, hOldFont);
            DeleteObject(hBoldFont);
        }
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_GAME_START:
            InitGame();
            ResizeWindowToFit(hWnd);
            InvalidateRect(hWnd, nullptr, TRUE);
            break;
        case IDM_GAME_SETTINGS:
            if (DialogBox(hInst, MAKEINTRESOURCE(IDD_SETTINGS), hWnd, SettingsDlgProc) == IDOK)
            {
                FreeGame();
                ResizeWindowToFit(hWnd);
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            break;
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    case WM_TIMER:
    {
        if (wParam == ID_TIMER_GAME)
        {
            g_nElapsedSeconds++;
            InvalidateRect(hWnd, nullptr, TRUE);
        }
    }
    break;
    case WM_LBUTTONDOWN:
    {
        if (g_gameState != GAME_PLAYING)
            break;

        int nMouseX = LOWORD(lParam);
        int nMouseY = HIWORD(lParam);

        if (nMouseY < STATUS_BAR_HEIGHT)
            break;

        int x = nMouseX / CELL_SIZE;
        int y = (nMouseY - STATUS_BAR_HEIGHT) / CELL_SIZE;

        if (x >= g_nWidth || y >= g_nHeight)
            break;
        if (g_pFlagged[y][x] || g_pRevealed[y][x])
            break;

        if (g_nRevealedCount == 0)
        {
            GenerateMines(x, y);
            SetTimer(hWnd, ID_TIMER_GAME, 1000, nullptr);
        }

        if (g_pMineField[y][x] == -1)
        {
            GameOver(false);
            InvalidateRect(hWnd, nullptr, TRUE);
            MessageBoxW(hWnd, L"游戏失败！踩到地雷了。", L"游戏结束", MB_OK | MB_ICONEXCLAMATION);
        }
        else
        {
            RevealCell(x, y);
            InvalidateRect(hWnd, nullptr, TRUE);
            CheckWin();
            if (g_gameState == GAME_WON)
            {
                MessageBoxW(hWnd, L"恭喜你！游戏胜利！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
            }
        }
    }
    break;
    case WM_LBUTTONDBLCLK:
    {
        if (g_gameState != GAME_PLAYING)
            break;

        int nMouseX = LOWORD(lParam);
        int nMouseY = HIWORD(lParam);

        if (nMouseY < STATUS_BAR_HEIGHT)
            break;

        int x = nMouseX / CELL_SIZE;
        int y = (nMouseY - STATUS_BAR_HEIGHT) / CELL_SIZE;

        if (x >= g_nWidth || y >= g_nHeight)
            break;

        DoubleClickReveal(x, y);
    }
    break;
    case WM_RBUTTONDOWN:
    {
        if (g_gameState != GAME_PLAYING)
            break;

        int nMouseX = LOWORD(lParam);
        int nMouseY = HIWORD(lParam);

        if (nMouseY < STATUS_BAR_HEIGHT)
            break;

        int x = nMouseX / CELL_SIZE;
        int y = (nMouseY - STATUS_BAR_HEIGHT) / CELL_SIZE;

        if (x >= g_nWidth || y >= g_nHeight)
            break;
        if (g_pRevealed[y][x])
            break;

        g_pFlagged[y][x] = !g_pFlagged[y][x];
        if (g_pFlagged[y][x])
            g_nFlaggedCount++;
        else
            g_nFlaggedCount--;

        InvalidateRect(hWnd, nullptr, TRUE);
    }
    break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rectClient;
        GetClientRect(hWnd, &rectClient);

        if (g_gameState == GAME_NOT_STARTED)
        {
            FillRect(hdc, &rectClient, (HBRUSH)(COLOR_WINDOW + 1));

            SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
            SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));

            WCHAR szMsg[] = L"请点击 游戏->开始 来开始新游戏";
            TextOutW(hdc, 20, 20, szMsg, (int)wcslen(szMsg));
        }
        else
        {
            DrawStatusBar(hdc, rectClient.right);

            for (int y = 0; y < g_nHeight; y++)
            {
                for (int x = 0; x < g_nWidth; x++)
                {
                    DrawCell(hdc, x, y);
                }
            }
        }

        EndPaint(hWnd, &ps);
    }
    break;
    case WM_DESTROY:
        if (g_hMainWnd)
        {
            KillTimer(g_hMainWnd, ID_TIMER_GAME);
        }
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
    {
        WCHAR szTemp[16];
        swprintf_s(szTemp, L"%d", g_nWidth);
        SetDlgItemTextW(hDlg, IDC_EDIT_WIDTH, szTemp);
        swprintf_s(szTemp, L"%d", g_nHeight);
        SetDlgItemTextW(hDlg, IDC_EDIT_HEIGHT, szTemp);
        swprintf_s(szTemp, L"%d", g_nMines);
        SetDlgItemTextW(hDlg, IDC_EDIT_MINES, szTemp);
        return (INT_PTR)TRUE;
    }
    case WM_COMMAND:
    {
        if (LOWORD(wParam) == IDOK)
        {
            WCHAR szTemp[16];
            int nWidth, nHeight, nMines;

            GetDlgItemTextW(hDlg, IDC_EDIT_WIDTH, szTemp, 16);
            nWidth = _wtoi(szTemp);
            GetDlgItemTextW(hDlg, IDC_EDIT_HEIGHT, szTemp, 16);
            nHeight = _wtoi(szTemp);
            GetDlgItemTextW(hDlg, IDC_EDIT_MINES, szTemp, 16);
            nMines = _wtoi(szTemp);

            if (nWidth < 5 || nWidth > 30 || nHeight < 5 || nHeight > 30)
            {
                MessageBoxW(hDlg, L"宽度和高度必须在 5-30 之间！", L"错误", MB_OK | MB_ICONERROR);
                return (INT_PTR)TRUE;
            }

            int nMaxMines = nWidth * nHeight - 9;
            if (nMines < 1 || nMines > nMaxMines)
            {
                WCHAR szMsg[64];
                swprintf_s(szMsg, L"地雷数量必须在 1-%d 之间！", nMaxMines);
                MessageBoxW(hDlg, szMsg, L"错误", MB_OK | MB_ICONERROR);
                return (INT_PTR)TRUE;
            }

            g_nWidth = nWidth;
            g_nHeight = nHeight;
            g_nMines = nMines;

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }
        else if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    }
    return (INT_PTR)FALSE;
}
