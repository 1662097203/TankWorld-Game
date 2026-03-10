#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define TILE_SIZE 40
#define MAP_WIDTH 15
#define MAP_HEIGHT 13
#define TANK_SPEED 2
#define BULLET_SPEED 6
#define MAX_ENEMIES 5
#define MAX_BULLETS 30

typedef enum {
    TILE_EMPTY,
    TILE_BRICK,
    TILE_STEEL,
    TILE_WATER,
    TILE_GRASS,
    TILE_BASE
} TileType;

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef struct {
    int x, y;
    Direction dir;
    int alive;
    int health;
    int isPlayer;
    int moveTimer;
    int shootTimer;
    COLORREF color;
} Tank;

typedef struct {
    int x, y;
    Direction dir;
    int alive;
    int isPlayer;
} Bullet;

typedef struct {
    int score;
    int lives;
    int level;
    int enemiesLeft;
    int gameOver;
    int gameWin;
} GameState;

HWND hwnd;
HDC hdc;
GameState game;
Tank player;
Tank enemies[MAX_ENEMIES];
Bullet bullets[MAX_BULLETS];
TileType map[MAP_HEIGHT][MAP_WIDTH];
int enemySpawnTimer = 0;
int enemySpawnCount = 0;
int keys[256] = {0};

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void InitGame();
void InitMap(int level);
void DrawGame(HDC hdc);
void DrawTank(HDC hdc, Tank* tank);
void DrawBullet(HDC hdc, Bullet* bullet);
void DrawTile(HDC hdc, int x, int y, TileType type);
void UpdateGame();
void UpdatePlayer();
void UpdateEnemies();
void UpdateBullets();
void MoveTank(Tank* tank, Direction dir);
void Shoot(Tank* tank);
int CanMove(int x, int y, int width, int height);
void SpawnEnemy();
int CheckCollision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2);
void HandleInput();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"TankBattle";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    
    RegisterClassW(&wc);
    
    hwnd = CreateWindowExW(0, L"TankBattle", L"Tank Battle World",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH + 16, WINDOW_HEIGHT + 39,
        NULL, NULL, hInstance, NULL);
    
    if (hwnd == NULL) return 0;
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    InitGame();
    
    MSG msg;
    DWORD lastTime = GetTickCount();
    
    while (1) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            DWORD currentTime = GetTickCount();
            if (currentTime - lastTime >= 16) {
                HandleInput();
                UpdateGame();
                InvalidateRect(hwnd, NULL, FALSE);
                lastTime = currentTime;
            }
        }
    }
    
    return (int)msg.wParam;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        
        case WM_KEYDOWN:
            keys[wParam] = 1;
            if (game.gameOver || game.gameWin) {
                if (wParam == VK_RETURN) {
                    if (game.gameWin) {
                        game.level++;
                        if (game.level > 5) {
                            game.level = 1;
                        }
                    }
                    InitGame();
                }
            }
            return 0;
        
        case WM_KEYUP:
            keys[wParam] = 0;
            return 0;
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            DrawGame(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void HandleInput() {
    if (game.gameOver || game.gameWin) return;
    
    static int shootCooldown = 0;
    shootCooldown--;
    
    if (keys[VK_UP] || keys['W'] || keys['w']) {
        player.dir = DIR_UP;
        MoveTank(&player, DIR_UP);
    }
    if (keys[VK_DOWN] || keys['S'] || keys['s']) {
        player.dir = DIR_DOWN;
        MoveTank(&player, DIR_DOWN);
    }
    if (keys[VK_LEFT] || keys['A'] || keys['a']) {
        player.dir = DIR_LEFT;
        MoveTank(&player, DIR_LEFT);
    }
    if (keys[VK_RIGHT] || keys['D'] || keys['d']) {
        player.dir = DIR_RIGHT;
        MoveTank(&player, DIR_RIGHT);
    }
    if ((keys[VK_SPACE] || keys['J'] || keys['j']) && shootCooldown <= 0) {
        Shoot(&player);
        shootCooldown = 15;
    }
}

void InitGame() {
    game.score = 0;
    game.lives = 3;
    game.level = 1;
    game.enemiesLeft = 15;
    game.gameOver = 0;
    game.gameWin = 0;
    enemySpawnCount = 0;
    enemySpawnTimer = 0;
    
    player.x = 7 * TILE_SIZE;
    player.y = 11 * TILE_SIZE;
    player.dir = DIR_UP;
    player.alive = 1;
    player.health = 1;
    player.isPlayer = 1;
    player.color = RGB(255, 200, 0);
    
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].alive = 0;
    }
    
    for (int i = 0; i < MAX_BULLETS; i++) {
        bullets[i].alive = 0;
    }
    
    InitMap(game.level);
}

void InitMap(int level) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            map[y][x] = TILE_EMPTY;
        }
    }
    
    map[MAP_HEIGHT - 1][7] = TILE_BASE;
    
    map[MAP_HEIGHT - 2][5] = TILE_STEEL;
    map[MAP_HEIGHT - 2][6] = TILE_STEEL;
    map[MAP_HEIGHT - 2][7] = TILE_BRICK;
    map[MAP_HEIGHT - 2][8] = TILE_STEEL;
    map[MAP_HEIGHT - 2][9] = TILE_STEEL;
    
    map[MAP_HEIGHT - 3][5] = TILE_STEEL;
    map[MAP_HEIGHT - 3][6] = TILE_BRICK;
    map[MAP_HEIGHT - 3][7] = TILE_BRICK;
    map[MAP_HEIGHT - 3][8] = TILE_BRICK;
    map[MAP_HEIGHT - 3][9] = TILE_STEEL;
    
 map[MAP_HEIGHT - 4][5] = TILE_STEEL;
    map[MAP_HEIGHT - 4][9] = TILE_STEEL;
    
    map[MAP_HEIGHT - 5][5] = TILE_STEEL;
    map[MAP_HEIGHT - 5][6] = TILE_STEEL;
    map[MAP_HEIGHT - 5][7] = TILE_STEEL;
    map[MAP_HEIGHT - 5][8] = TILE_STEEL;
    map[MAP_HEIGHT - 5][9] = TILE_STEEL;
    
    map[MAP_HEIGHT - 6][5] = TILE_STEEL;
    map[MAP_HEIGHT - 6][9] = TILE_STEEL;
    
    int patterns[5][13][15] = {
        {
            {0,0,0,1,0,0,0,0,0,0,1,0,0,0,0},
            {0,1,1,1,0,0,2,0,0,1,1,1,0,0,0},
            {0,1,0,0,0,1,1,1,0,0,0,1,0,0,0},
            {0,0,0,1,0,0,0,0,0,1,0,0,0,1,0},
            {1,1,0,0,0,1,0,1,0,0,0,1,1,0,0},
            {0,0,0,1,0,0,0,0,0,1,0,0,0,0,0},
            {0,1,0,0,0,0,1,0,0,0,0,1,0,1,0},
            {0,0,0,0,1,0,0,0,1,0,0,0,0,0,0},
            {1,0,1,0,0,0,1,1,0,0,1,0,1,0,0},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
        },
        {
            {2,0,0,1,1,0,0,0,0,1,1,0,0,0,2},
            {0,0,1,0,0,0,1,1,0,0,0,1,0,0,0},
            {0,1,0,0,1,0,0,0,0,1,0,0,1,0,0},
            {1,0,0,1,0,0,1,1,0,0,1,0,0,1,0},
            {0,0,1,0,0,1,0,0,1,0,0,1,0,0,0},
            {0,1,0,0,1,0,0,0,0,1,0,0,1,0,0},
            {1,0,0,1,0,0,1,1,0,0,1,0,0,1,0},
            {0,0,1,0,0,1,0,0,1,0,0,1,0,0,0},
            {0,1,0,0,1,0,0,0,0,1,0,0,1,0,0},
            {1,0,0,1,0,0,1,1,0,0,1,0,0,1,0}
        },
        {
            {0,0,2,0,0,0,1,1,1,0,0,0,2,0,0},
            {0,1,1,0,0,1,0,0,0,1,0,0,1,1,0},
            {0,1,0,0,1,0,0,1,0,0,1,0,0,1,0},
            {0,0,0,1,0,0,1,1,1,0,0,1,0,0,0},
            {1,0,1,0,0,1,0,0,0,1,0,0,1,0,1},
            {0,0,0,0,1,0,0,1,0,0,1,0,0,0,0},
            {0,1,0,1,0,0,1,1,1,0,0,1,0,1,0},
            {1,0,0,0,0,1,0,0,0,1,0,0,0,0,1},
            {0,0,1,0,1,0,0,1,0,0,1,0,1,0,0},
            {0,1,0,0,0,0,1,1,1,0,0,0,0,1,0}
        },
        {
            {2,0,0,0,1,1,0,0,0,1,1,0,0,0,2},
            {0,0,1,0,1,0,0,1,0,0,1,0,1,0,0},
            {0,1,1,0,0,0,1,1,1,0,0,0,1,1,0},
            {0,1,0,0,1,0,0,0,0,1,0,0,0,1,0},
            {0,0,0,1,1,1,0,1,1,1,1,0,1,0,0},
            {1,0,1,0,0,0,0,0,0,0,0,0,0,1,1},
            {0,0,0,0,1,1,1,0,1,1,1,0,0,0,0},
            {0,1,0,0,0,0,0,1,0,0,0,0,0,1,0},
            {0,0,1,1,0,1,0,0,0,1,0,1,1,0,0},
            {1,0,0,0,0,0,1,1,1,0,0,0,0,0,1}
        },
        {
            {2,0,1,1,0,0,0,0,0,0,0,1,1,0,2},
            {0,0,1,0,0,1,1,0,1,1,0,0,1,0,0},
            {0,1,0,0,1,1,0,0,0,1,1,0,0,1,0},
            {1,0,0,1,0,0,0,1,0,0,0,1,0,0,1},
            {1,0,1,0,0,1,1,0,1,1,0,0,1,0,1},
            {0,0,0,0,1,0,0,0,0,0,1,0,0,0,0},
            {0,1,0,1,0,0,1,1,1,0,0,1,0,1,0},
            {1,0,0,0,0,1,0,0,0,1,0,0,0,0,1},
            {0,0,1,0,1,0,0,1,0,0,1,0,1,0,0},
            {0,1,0,0,0,0,1,1,1,0,0,0,0,1,0}
        }
    };
    
    int patternIndex = (level - 1) % 5;
    for (int y = 0; y < 10; y++) {
        for (int x = 0; x < 15; x++) {
            int val = patterns[patternIndex][y][x];
            if (val == 1) {
                map[y + 1][x] = TILE_BRICK;
            } else if (val == 2) {
                map[y + 1][x] = TILE_STEEL;
            }
        }
    }
    
    srand((unsigned int)time(NULL) + level * 1000);
    
    int waterCount = 2 + level;
    for (int i = 0; i < waterCount; i++) {
        int x, y;
        int attempts = 0;
        do {
            x = rand() % MAP_WIDTH;
            y = rand() % (MAP_HEIGHT - 4) + 1;
            attempts++;
        } while (map[y][x] != TILE_EMPTY && attempts < 50);
        
        if (attempts < 50) {
            map[y][x] = TILE_WATER;
        }
    }
    
    map[11][7] = TILE_EMPTY;
    map[11][6] = TILE_EMPTY;
    map[11][8] = TILE_EMPTY;
    map[10][7] = TILE_EMPTY;
    
    map[0][0] = TILE_EMPTY;
    map[0][1] = TILE_EMPTY;
    map[1][0] = TILE_EMPTY;
    
    map[0][7] = TILE_EMPTY;
    map[0][6] = TILE_EMPTY;
    map[0][8] = TILE_EMPTY;
    map[1][7] = TILE_EMPTY;
    
    map[0][14] = TILE_EMPTY;
    map[0][13] = TILE_EMPTY;
    map[1][14] = TILE_EMPTY;
}

void DrawGame(HDC hdc) {
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
    SelectObject(memDC, memBitmap);
    
    HBRUSH blackBrush = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(memDC, &(RECT){0, 0, WINDOW_WIDTH, WINDOW_HEIGHT}, blackBrush);
    DeleteObject(blackBrush);
    
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            DrawTile(memDC, x * TILE_SIZE, y * TILE_SIZE, map[y][x]);
        }
    }
    
    if (player.alive) {
        DrawTank(memDC, &player);
    }
    
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive) {
            DrawTank(memDC, &enemies[i]);
        }
    }
    
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].alive) {
            DrawBullet(memDC, &bullets[i]);
        }
    }
    
    SetBkMode(memDC, TRANSPARENT);
    SetTextColor(memDC, RGB(255, 255, 255));
    HFONT font = CreateFontW(20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Arial");
    SelectObject(memDC, font);
    
    wchar_t text[100];
    swprintf(text, 100, L"Score: %d  Lives: %d  Level: %d  Enemies: %d", 
            game.score, game.lives, game.level, game.enemiesLeft);
    TextOutW(memDC, 10, WINDOW_HEIGHT - 30, text, (int)wcslen(text));
    
    DeleteObject(font);
    
    if (game.gameOver) {
        SetTextColor(memDC, RGB(255, 0, 0));
        font = CreateFontW(48, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Arial");
        SelectObject(memDC, font);
        TextOutW(memDC, WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 - 30, L"GAME OVER!", 10);
        TextOutW(memDC, WINDOW_WIDTH / 2 - 120, WINDOW_HEIGHT / 2 + 30, L"Press ENTER to restart", 22);
        DeleteObject(font);
    } else if (game.gameWin) {
        SetTextColor(memDC, RGB(0, 255, 0));
        font = CreateFontW(48, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Arial");
        SelectObject(memDC, font);
        TextOutW(memDC, WINDOW_WIDTH / 2 - 80, WINDOW_HEIGHT / 2 - 30, L"YOU WIN!", 8);
        TextOutW(memDC, WINDOW_WIDTH / 2 - 120, WINDOW_HEIGHT / 2 + 30, L"Press ENTER for next level", 26);
        DeleteObject(font);
    }
    
    BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, memDC, 0, 0, SRCCOPY);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

void DrawTank(HDC hdc, Tank* tank) {
    int x = tank->x;
    int y = tank->y;
    int size = TILE_SIZE;
    
    HBRUSH bodyBrush = CreateSolidBrush(tank->color);
    HBRUSH darkBrush = CreateSolidBrush(RGB(50, 50, 50));
    HPEN blackPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    
    SelectObject(hdc, blackPen);
    SelectObject(hdc, bodyBrush);
    
    Rectangle(hdc, x + 5, y + 5, x + size - 5, y + size - 5);
    
    SelectObject(hdc, darkBrush);
    Rectangle(hdc, x + 2, y + 2, x + 10, y + size - 2);
    Rectangle(hdc, x + size - 10, y + 2, x + size - 2, y + size - 2);
    
    SelectObject(hdc, bodyBrush);
    int barrelX = x + size / 2 - 4;
    int barrelY = y + size / 2 - 4;
    int barrelW = 8;
    int barrelH = size / 2 - 2;
    
    switch (tank->dir) {
        case DIR_UP:
            Rectangle(hdc, barrelX, y, barrelX + barrelW, y + size / 2);
            break;
        case DIR_DOWN:
            Rectangle(hdc, barrelX, y + size / 2, barrelX + barrelW, y + size);
            break;
        case DIR_LEFT:
            Rectangle(hdc, x, barrelY, x + size / 2, barrelY + barrelW);
            break;
        case DIR_RIGHT:
            Rectangle(hdc, x + size / 2, barrelY, x + size, barrelY + barrelW);
            break;
    }
    
    DeleteObject(bodyBrush);
    DeleteObject(darkBrush);
    DeleteObject(blackPen);
}

void DrawBullet(HDC hdc, Bullet* bullet) {
    HBRUSH bulletBrush = CreateSolidBrush(RGB(255, 255, 0));
    SelectObject(hdc, bulletBrush);
    
    Ellipse(hdc, bullet->x - 3, bullet->y - 3, bullet->x + 3, bullet->y + 3);
    
    DeleteObject(bulletBrush);
}

void DrawTile(HDC hdc, int x, int y, TileType type) {
    HBRUSH brush = NULL;
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HFONT font = NULL;
    SelectObject(hdc, pen);
    
    switch (type) {
        case TILE_BRICK:
            brush = CreateSolidBrush(RGB(180, 100, 60));
            SelectObject(hdc, brush);
            Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    if ((i + j) % 2 == 0) {
                        Rectangle(hdc, x + i * 10, y + j * 10, 
                                 x + (i + 1) * 10, y + (j + 1) * 10);
                    }
                }
            }
            break;
        case TILE_STEEL:
            brush = CreateSolidBrush(RGB(150, 150, 150));
            SelectObject(hdc, brush);
            Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, x + TILE_SIZE, y + TILE_SIZE);
            MoveToEx(hdc, x + TILE_SIZE, y, NULL);
            LineTo(hdc, x, y + TILE_SIZE);
            break;
        case TILE_WATER:
            brush = CreateSolidBrush(RGB(0, 100, 200));
            SelectObject(hdc, brush);
            Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
            SelectObject(hdc, GetStockObject(WHITE_PEN));
            for (int i = 0; i < 3; i++) {
                Arc(hdc, x + 5, y + 8 + i * 12, x + 35, y + 18 + i * 12,
                    x + 5, y + 13 + i * 12, x + 35, y + 13 + i * 12);
            }
            break;
        case TILE_GRASS:
            brush = CreateSolidBrush(RGB(0, 150, 0));
            SelectObject(hdc, brush);
            Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
            break;
        case TILE_BASE:
            brush = CreateSolidBrush(RGB(255, 0, 0));
            SelectObject(hdc, brush);
            Rectangle(hdc, x, y, x + TILE_SIZE, y + TILE_SIZE);
            font = CreateFontW(20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Arial");
            SelectObject(hdc, font);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            TextOutW(hdc, x + 5, y + 8, L"BASE", 4);
            DeleteObject(font);
            break;
        default:
            break;
    }
    
    if (brush) DeleteObject(brush);
    DeleteObject(pen);
}

void UpdateGame() {
    if (game.gameOver || game.gameWin) return;
    
    UpdatePlayer();
    UpdateEnemies();
    UpdateBullets();
    
    if (game.enemiesLeft > 0 && enemySpawnCount < game.enemiesLeft) {
        enemySpawnTimer++;
        if (enemySpawnTimer >= 90) {
            SpawnEnemy();
            enemySpawnTimer = 0;
        }
    }
    
    if (game.enemiesLeft <= 0 && enemySpawnCount >= game.enemiesLeft) {
        int allDead = 1;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].alive) {
                allDead = 0;
                break;
            }
        }
        if (allDead) {
            game.gameWin = 1;
        }
    }
}

void UpdatePlayer() {
    if (!player.alive) {
        game.lives--;
        if (game.lives <= 0) {
            game.gameOver = 1;
        } else {
            player.x = 7 * TILE_SIZE;
            player.y = 11 * TILE_SIZE;
            player.dir = DIR_UP;
            player.alive = 1;
        }
    }
}

void UpdateEnemies() {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) continue;
        
        enemies[i].moveTimer++;
        enemies[i].shootTimer++;
        
        if (enemies[i].moveTimer >= 30) {
            enemies[i].moveTimer = 0;
            
            int rand_val = rand() % 10;
            if (rand_val < 3) {
                int dx = player.x - enemies[i].x;
                int dy = player.y - enemies[i].y;
                if (abs(dx) > abs(dy)) {
                    enemies[i].dir = (dx > 0) ? DIR_RIGHT : DIR_LEFT;
                } else {
                    enemies[i].dir = (dy > 0) ? DIR_DOWN : DIR_UP;
                }
            } else if (rand_val < 5) {
                enemies[i].dir = rand() % 4;
            }
            
            MoveTank(&enemies[i], enemies[i].dir);
        }
        
        if (enemies[i].shootTimer >= 90) {
            enemies[i].shootTimer = 0;
            Shoot(&enemies[i]);
        }
    }
}

void UpdateBullets() {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].alive) continue;
        
        switch (bullets[i].dir) {
            case DIR_UP: bullets[i].y -= BULLET_SPEED; break;
            case DIR_DOWN: bullets[i].y += BULLET_SPEED; break;
            case DIR_LEFT: bullets[i].x -= BULLET_SPEED; break;
            case DIR_RIGHT: bullets[i].x += BULLET_SPEED; break;
        }
        
        if (bullets[i].x < 0 || bullets[i].x >= MAP_WIDTH * TILE_SIZE ||
            bullets[i].y < 0 || bullets[i].y >= MAP_HEIGHT * TILE_SIZE) {
            bullets[i].alive = 0;
            continue;
        }
        
        int tileX = bullets[i].x / TILE_SIZE;
        int tileY = bullets[i].y / TILE_SIZE;
        
        if (tileX >= 0 && tileX < MAP_WIDTH && tileY >= 0 && tileY < MAP_HEIGHT) {
            TileType tile = map[tileY][tileX];
            if (tile == TILE_BRICK) {
                map[tileY][tileX] = TILE_EMPTY;
                bullets[i].alive = 0;
                continue;
            } else if (tile == TILE_STEEL) {
                bullets[i].alive = 0;
                continue;
            } else if (tile == TILE_BASE) {
                game.gameOver = 1;
                bullets[i].alive = 0;
                continue;
            }
        }
        
        if (bullets[i].isPlayer) {
            for (int j = 0; j < MAX_ENEMIES; j++) {
                if (enemies[j].alive && CheckCollision(
                    bullets[i].x - 3, bullets[i].y - 3, 6, 6,
                    enemies[j].x, enemies[j].y, TILE_SIZE, TILE_SIZE)) {
                    enemies[j].alive = 0;
                    bullets[i].alive = 0;
                    game.score += 100;
                    break;
                }
            }
        } else {
            if (player.alive && CheckCollision(
                bullets[i].x - 3, bullets[i].y - 3, 6, 6,
                player.x, player.y, TILE_SIZE, TILE_SIZE)) {
                player.alive = 0;
                bullets[i].alive = 0;
            }
        }
    }
}

void MoveTank(Tank* tank, Direction dir) {
    int newX = tank->x;
    int newY = tank->y;
    
    switch (dir) {
        case DIR_UP: newY -= TANK_SPEED; break;
        case DIR_DOWN: newY += TANK_SPEED; break;
        case DIR_LEFT: newX -= TANK_SPEED; break;
        case DIR_RIGHT: newX += TANK_SPEED; break;
    }
    
    if (CanMove(newX, newY, TILE_SIZE, TILE_SIZE)) {
        tank->x = newX;
        tank->y = newY;
    }
    tank->dir = dir;
}

void Shoot(Tank* tank) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].alive) {
            bullets[i].alive = 1;
            bullets[i].dir = tank->dir;
            bullets[i].isPlayer = tank->isPlayer;
            
            switch (tank->dir) {
                case DIR_UP:
                    bullets[i].x = tank->x + TILE_SIZE / 2;
                    bullets[i].y = tank->y;
                    break;
                case DIR_DOWN:
                    bullets[i].x = tank->x + TILE_SIZE / 2;
                    bullets[i].y = tank->y + TILE_SIZE;
                    break;
                case DIR_LEFT:
                    bullets[i].x = tank->x;
                    bullets[i].y = tank->y + TILE_SIZE / 2;
                    break;
                case DIR_RIGHT:
                    bullets[i].x = tank->x + TILE_SIZE;
                    bullets[i].y = tank->y + TILE_SIZE / 2;
                    break;
            }
            break;
        }
    }
}

int CanMove(int x, int y, int width, int height) {
    if (x < 0 || y < 0 || x + width > MAP_WIDTH * TILE_SIZE || y + height > MAP_HEIGHT * TILE_SIZE) {
        return 0;
    }
    
    int tileX1 = x / TILE_SIZE;
    int tileY1 = y / TILE_SIZE;
    int tileX2 = (x + width - 1) / TILE_SIZE;
    int tileY2 = (y + height - 1) / TILE_SIZE;
    
    for (int ty = tileY1; ty <= tileY2; ty++) {
        for (int tx = tileX1; tx <= tileX2; tx++) {
            if (tx >= 0 && tx < MAP_WIDTH && ty >= 0 && ty < MAP_HEIGHT) {
                TileType tile = map[ty][tx];
                if (tile == TILE_BRICK || tile == TILE_STEEL || tile == TILE_WATER || tile == TILE_BASE) {
                    return 0;
                }
            }
        }
    }
    
    if (!player.isPlayer) {
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].alive && enemies[i].x != x && enemies[i].y != y) {
                if (CheckCollision(x, y, width, height, enemies[i].x, enemies[i].y, TILE_SIZE, TILE_SIZE)) {
                    return 0;
                }
            }
        }
    }
    
    return 1;
}

void SpawnEnemy() {
    int spawnPoints[3][2] = {{0, 0}, {7 * TILE_SIZE, 0}, {14 * TILE_SIZE, 0}};
    int spawnIndex = rand() % 3;
    
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) {
            enemies[i].alive = 1;
            enemies[i].x = spawnPoints[spawnIndex][0];
            enemies[i].y = spawnPoints[spawnIndex][1];
            enemies[i].dir = DIR_DOWN;
            enemies[i].health = 1;
            enemies[i].isPlayer = 0;
            enemies[i].color = RGB(0, 150, 0);
            enemies[i].moveTimer = 0;
            enemies[i].shootTimer = 0;
            enemySpawnCount++;
            break;
        }
    }
}

int CheckCollision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}
