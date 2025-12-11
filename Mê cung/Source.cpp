#define _CRT_SECURE_NO_WARNINGS 

#include <iostream>
#include <vector>
#include <string>
#include <conio.h>
#include <Windows.h>
#include <ctime>
#include <cstdlib>
#include <climits>
#include <stack>
#include <algorithm> 
#include <iomanip>

using namespace std;

const int CONSOLE_WIDTH = 120;
const int CONSOLE_HEIGHT = 50;

const int SPLIT_COL = 35;
const int SPLIT_ROW_MENU = 12;

const int MAZE_W = 65;
const int MAZE_H = 23;

const int MAZE_OFFSET_X = SPLIT_COL + (CONSOLE_WIDTH - SPLIT_COL - MAZE_W) / 2;
const int MAZE_OFFSET_Y = 5;

const int INF = INT_MAX;

const unsigned char CHAR_WALL = 219;
const char CHAR_PATH = ' ';
const char CHAR_START = 'S';
const char CHAR_END = 'E';
const unsigned char CHAR_VISITED = 176;
const unsigned char CHAR_PATH_SOL = 219;

struct Point {
    int r, c;
    bool operator==(const Point& other) const { return r == other.r && c == other.c; }
    bool operator!=(const Point& other) const { return !(*this == other); }
};

int maze[MAZE_H][MAZE_W];
Point startPos = { 1, 1 };
Point endPos = { MAZE_H - 2, MAZE_W - 2 };
Point parent[MAZE_H][MAZE_W];

void setupConsole() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hOut, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hOut, &cursorInfo);

    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    GetCurrentConsoleFontEx(hOut, FALSE, &cfi);
    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 16;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy(cfi.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(hOut, FALSE, &cfi);

    COORD bufferSize = { (short)CONSOLE_WIDTH, (short)CONSOLE_HEIGHT };
    SetConsoleScreenBufferSize(hOut, bufferSize);

    SMALL_RECT windowSize = { 0, 0, (short)(CONSOLE_WIDTH - 1), (short)(CONSOLE_HEIGHT - 1) };
    if (!SetConsoleWindowInfo(hOut, TRUE, &windowSize)) {
        windowSize = { 0, 0, (short)(CONSOLE_WIDTH - 1), (short)(CONSOLE_HEIGHT - 5) };
        SetConsoleWindowInfo(hOut, TRUE, &windowSize);
    }

    SetConsoleTitle(L"DIJKSTRA VISUALIZATION");
    system("color 07");

    HWND consoleWindow = GetConsoleWindow();
    RECT rect;
    GetWindowRect(consoleWindow, &rect);
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = rect.right - rect.left;
    int winH = rect.bottom - rect.top;
    MoveWindow(consoleWindow, (screenW - winW) / 2, (screenH - winH) / 2, winW, winH, TRUE);

    LONG style = GetWindowLong(consoleWindow, GWL_STYLE);
    style &= ~WS_MAXIMIZEBOX;
    style &= ~WS_SIZEBOX;
    SetWindowLong(consoleWindow, GWL_STYLE, style);
}

void gotoXY(int x, int y) {
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void textColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void drawFrames() {
    system("cls");
    textColor(11);

    for (int y = 2; y < CONSOLE_HEIGHT - 1; y++) {
        gotoXY(0, y); cout << (char)219;
        gotoXY(CONSOLE_WIDTH - 1, y); cout << (char)219;
    }

    for (int y = 2; y < CONSOLE_HEIGHT - 1; y++) {
        gotoXY(SPLIT_COL, y); cout << (char)219;
    }

    for (int x = 0; x < CONSOLE_WIDTH; x++) {
        gotoXY(x, 1); cout << (char)220;
        gotoXY(x, CONSOLE_HEIGHT - 1); cout << (char)223;
    }


    for (int x = 1; x < SPLIT_COL; x++) {
        gotoXY(x, SPLIT_ROW_MENU); cout << (char)220;
    }

    textColor(10);
    gotoXY(12, 3); cout << "HUONG DAN";
    textColor(15);
    gotoXY(2, 5); cout << "Mui ten : Di chuyen";
    gotoXY(2, 6); cout << "Space   : Dat/Xoa tuong";
    gotoXY(2, 7); cout << "S / E   : Dat Start/End";
    gotoXY(2, 8); cout << "Enter   : Chon / Luu";
    gotoXY(2, 9); cout << "ESC     : Quay lai";

    textColor(11);
    gotoXY(15, SPLIT_ROW_MENU + 2); cout << "MENU";
    textColor(14);


    string title = "Trien khai thuat toan Dijkstra trong viec giai bai toan tim loi thoat me cung";


    int rightPanelWidth = CONSOLE_WIDTH - SPLIT_COL;
    int xPos = SPLIT_COL + (rightPanelWidth - (int)title.length()) / 2;

    gotoXY(xPos, 3);
    cout << title;
}

void drawMenu(int selection) {
    const string items[] = {
        "TAO ME CUNG NGAU NHIEN",
        "CHINH SUA ME CUNG (CUSTOM)",
        "CHAY THUAT TOAN DIJKSTRA",
        "XOA HET (TAO MOI)",
        "THOAT CHUONG TRINH"
    };
    int numItems = 5;

    for (int i = 0; i < numItems; i++) {
        int y = SPLIT_ROW_MENU + 5 + i * 2;
        textColor(0);
        gotoXY(2, y);
        for (int k = 0; k < SPLIT_COL - 3; k++) cout << " ";

        if (i == selection) {
            textColor(224);
            gotoXY(2, y);
            cout << " " << items[i];
            int padding = (SPLIT_COL - 4) - (items[i].length() + 1);
            for (int k = 0; k < padding; k++) cout << " ";
        }
        else {
            textColor(10);
            gotoXY(2, y);
            cout << " " << items[i];
        }
    }
    textColor(0);
}

void initMaze(bool fullWall = true) {
    for (int i = 0; i < MAZE_H; i++) {
        for (int j = 0; j < MAZE_W; j++) {
            if (i == 0 || i == MAZE_H - 1 || j == 0 || j == MAZE_W - 1)
                maze[i][j] = 1;
            else
                maze[i][j] = fullWall ? 1 : 0;
        }
    }
    maze[startPos.r][startPos.c] = 0;
    maze[endPos.r][endPos.c] = 0;
}

void drawCell(int r, int c, int type) {
    if (r < 0 || r >= MAZE_H || c < 0 || c >= MAZE_W) return;

    gotoXY(MAZE_OFFSET_X + c, MAZE_OFFSET_Y + r);

    if (r == startPos.r && c == startPos.c) {
        textColor(9); cout << CHAR_START; return;
    }
    if (r == endPos.r && c == endPos.c) {
        textColor(12); cout << CHAR_END; return;
    }

    switch (type) {
    case 1: textColor(8); cout << CHAR_WALL; break;
    case 0: textColor(0); cout << CHAR_PATH; break;
    case 2: textColor(6); cout << CHAR_VISITED; break;
    case 3: textColor(10); cout << CHAR_PATH_SOL; break;
    }
    textColor(0);
}

void drawFullMaze() {
    for (int i = 0; i < MAZE_H; i++) {
        for (int j = 0; j < MAZE_W; j++) {
            drawCell(i, j, maze[i][j]);
        }
    }
}

void generateRandomMaze() {
    initMaze(true);
    stack<Point> s;
    s.push(startPos);
    maze[startPos.r][startPos.c] = 0;

    int dr[] = { -2, 2, 0, 0 };
    int dc[] = { 0, 0, -2, 2 };
    srand((unsigned int)time(0));

    while (!s.empty()) {
        Point curr = s.top();
        vector<int> dirs = { 0, 1, 2, 3 };

        for (int i = 0; i < 4; i++) {
            int r = rand() % 4;
            swap(dirs[i], dirs[r]);
        }

        bool moved = false;
        for (int i : dirs) {
            int nr = curr.r + dr[i];
            int nc = curr.c + dc[i];

            if (nr > 0 && nr < MAZE_H - 1 && nc > 0 && nc < MAZE_W - 1 && maze[nr][nc] == 1) {
                maze[curr.r + dr[i] / 2][curr.c + dc[i] / 2] = 0;
                maze[nr][nc] = 0;
                s.push({ nr, nc });
                moved = true;
                break;
            }
        }
        if (!moved) s.pop();
    }

    maze[endPos.r][endPos.c] = 0;
    if (endPos.c > 1) {
        maze[endPos.r][endPos.c - 1] = 0;
    }

    for (int i = 2; i < MAZE_H - 2; i++) {
        for (int j = 2; j < MAZE_W - 2; j++) {
            if (maze[i][j] == 1) {
                if (rand() % 100 < 15) maze[i][j] = 0;
            }
        }
    }

    drawFullMaze();

    gotoXY(0, 0); for (int k = 0; k < CONSOLE_WIDTH; k++) cout << " ";
    gotoXY(2, 0); textColor(10); cout << "DA TAO XONG ME CUNG!";
    (void)_getch();
    gotoXY(2, 0); for (int k = 0; k < 30; k++) cout << " ";
}

void editMazeMode() {
    Point cur = startPos;
    gotoXY(0, 0); for (int k = 0; k < CONSOLE_WIDTH; k++) cout << " ";
    gotoXY(2, 0); textColor(14); cout << "[EDIT MODE] Move: Arrow | Wall: Space";

    while (true) {
        gotoXY(MAZE_OFFSET_X + cur.c, MAZE_OFFSET_Y + cur.r);
        textColor(192);
        if (cur == startPos) cout << "S";
        else if (cur == endPos) cout << "E";
        else cout << (maze[cur.r][cur.c] == 1 ? (char)CHAR_WALL : '_');

        int key = _getch();
        drawCell(cur.r, cur.c, maze[cur.r][cur.c]);

        if (key == 224) {
            key = _getch();
            if (key == 72 && cur.r > 1) cur.r--;
            if (key == 80 && cur.r < MAZE_H - 2) cur.r++;
            if (key == 75 && cur.c > 1) cur.c--;
            if (key == 77 && cur.c < MAZE_W - 2) cur.c++;
        }
        else if (key == 32) {
            if (cur != startPos && cur != endPos) maze[cur.r][cur.c] = 1 - maze[cur.r][cur.c];
        }
        else if (key == 's' || key == 'S') {
            if (maze[cur.r][cur.c] != 1 && cur != endPos) {
                Point oldS = startPos; startPos = cur;
                drawCell(oldS.r, oldS.c, maze[oldS.r][oldS.c]);
                drawCell(startPos.r, startPos.c, maze[startPos.r][startPos.c]);
            }
        }
        else if (key == 'e' || key == 'E') {
            if (maze[cur.r][cur.c] != 1 && cur != startPos) {
                Point oldE = endPos; endPos = cur;
                drawCell(oldE.r, oldE.c, maze[oldE.r][oldE.c]);
                drawCell(endPos.r, endPos.c, maze[endPos.r][endPos.c]);
            }
        }
        else if (key == 13 || key == 27) break;
    }
    gotoXY(0, 0); for (int k = 0; k < CONSOLE_WIDTH; k++) cout << " ";
    drawFullMaze();
}

void runDijkstra() {
    for (int i = 0; i < MAZE_H; i++)
        for (int j = 0; j < MAZE_W; j++)
            if (maze[i][j] == 2 || maze[i][j] == 3) {
                maze[i][j] = 0;
                drawCell(i, j, 0);
            }

    int dist[MAZE_H][MAZE_W];
    bool visited[MAZE_H][MAZE_W];
    for (int i = 0; i < MAZE_H; i++)
        for (int j = 0; j < MAZE_W; j++) {
            dist[i][j] = INF;
            visited[i][j] = false;
        }

    dist[startPos.r][startPos.c] = 0;
    int dr[] = { -1, 1, 0, 0 };
    int dc[] = { 0, 0, -1, 1 };
    int visitedCount = 0;

    gotoXY(0, 0); for (int k = 0; k < CONSOLE_WIDTH; k++) cout << " ";

    clock_t beginTime = clock();

    while (true) {
        int minDist = INF;
        Point u = { -1, -1 };

        for (int i = 0; i < MAZE_H; i++) {
            for (int j = 0; j < MAZE_W; j++) {
                if (!visited[i][j] && dist[i][j] < minDist) {
                    minDist = dist[i][j];
                    u = { i, j };
                }
            }
        }

        if (u.r == -1 || minDist == INF) break;
        if (u == endPos) break;

        visited[u.r][u.c] = true;
        visitedCount++;

        gotoXY(2, 0); textColor(6);
        cout << "Visited : " << visitedCount;

        double currentSeconds = (double)(clock() - beginTime) / CLOCKS_PER_SEC;
        gotoXY(25, 0); textColor(12);
        cout << "time : " << fixed << setprecision(2) << currentSeconds << "s";

        if (u != startPos) {
            maze[u.r][u.c] = 2;
            drawCell(u.r, u.c, 2);
        }

        if (u.c % 2 == 0) Sleep(1);

        for (int k = 0; k < 4; k++) {
            int nr = u.r + dr[k];
            int nc = u.c + dc[k];
            if (nr >= 0 && nr < MAZE_H && nc >= 0 && nc < MAZE_W && maze[nr][nc] != 1) {
                if (!visited[nr][nc] && dist[u.r][u.c] + 1 < dist[nr][nc]) {
                    dist[nr][nc] = dist[u.r][u.c] + 1;
                    parent[nr][nc] = u;
                }
            }
        }
    }

    clock_t endTime = clock();
    double finalSeconds = (double)(endTime - beginTime) / CLOCKS_PER_SEC;

    gotoXY(25, 0); textColor(12);
    cout << "time : " << fixed << setprecision(2) << finalSeconds << "s";

    if (dist[endPos.r][endPos.c] != INF) {
        vector<Point> path;
        Point curr = endPos;
        while (curr != startPos) {
            if (curr != endPos) path.push_back(curr);
            curr = parent[curr.r][curr.c];
        }

        for (int i = path.size() - 1; i >= 0; i--) {
            maze[path[i].r][path[i].c] = 3;
            drawCell(path[i].r, path[i].c, 3);

            gotoXY(55, 0); textColor(10);
            cout << "Number of browsing steps : " << (path.size() - i);

            Sleep(15);
        }
        gotoXY(88, 0);
        textColor(14);
        cout << " | DA TIM THAY DUONG DI!";
    }
    else {
        gotoXY(55, 0); textColor(12);
        cout << "KET QUA: Khong tim thay duong di!";
    }

    (void)_getch();
}

int main() {
    setupConsole();
    drawFrames();

    initMaze(false);
    drawFullMaze();

    int selection = 0;
    while (true) {
        drawMenu(selection);
        int key = _getch();
        if (key == 224) {
            key = _getch();
            if (key == 72) { selection--; if (selection < 0) selection = 4; }
            else if (key == 80) { selection++; if (selection > 4) selection = 0; }
        }
        else if (key == 13) {
            switch (selection) {
            case 0: generateRandomMaze(); break;
            case 1: editMazeMode(); break;
            case 2: runDijkstra(); break;
            case 3:
                initMaze(false);
                drawFullMaze();
                gotoXY(0, 0); for (int k = 0; k < CONSOLE_WIDTH; k++) cout << " ";
                gotoXY(2, 0); textColor(10); cout << "Da xoa trang me cung!";
                Sleep(500);
                gotoXY(2, 0); for (int k = 0; k < 30; k++) cout << " ";
                break;
            case 4: system("cls"); return 0;
            }
        }
    }
    return 0;
}