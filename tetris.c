#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#define W 10
#define H 20

static const char shapes[7][4][4][5] = {
    {
        {"....","1111","....","...."},
        {"..1.","..1.","..1.","..1."},
        {"....","1111","....","...."},
        {"..1.","..1.","..1.","..1."}
    },
    {
        {"....",".22.",".22.","...."},
        {"....",".22.",".22.","...."},
        {"....",".22.",".22.","...."},
        {"....",".22.",".22.","...."}
    },
    {
        {"....",".3..","333.","...."},
        {"....",".33.",".3..",".3.."},
        {"....","333.",".3..","...."},
        {"....",".3..",".33.",".3.."}
    },
    {
        {"....","44..",".44.","...."},
        {"....","..4.",".44.",".4.."},
        {"....","44..",".44.","...."},
        {"....","..4.",".44.",".4.."}
    },
    {
        {"5...","555.","....","...."},
        {".55.",".5..",".5..","...."},
        {"555.","..5.","....","...."},
        {".5..",".5..","55..","...."}
    },
{
        {"....",".66.","66..","...."},
        {"....",".6..",".66.","..6."},
        {"....",".66.","66..","...."},
        {"....",".6..",".66.","..6."}
    },
    {
        {"..7.","777.","....","...."},
        {".77.",".7..",".7..","...."},
        {"777.","7...","....","...."},
        {".7..",".7..","77..","...."}
    }
};

static int validate_shapes(void) {
    int type, rotation, r, c, count;
    for (type = 0; type < 7; type++) {
        for (rotation = 0; rotation < 4; rotation++) {
            count = 0;
            for (r = 0; r < 4; r++) {
                for (c = 0; c < 4; c++) {
                    if (shapes[type][rotation][r][c] != '.') count++;
                }
            }
            if (count != 4) return 0;
        }
    }
    return 1;
}

typedef struct {
    int type;
    int rotation;
    int x;
    int y;
} Piece;

static char board[H][W];
static Piece piece;
static int bag[7];
static int bag_index;
static int score;
static int lines;

static void swap_int(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void shuffle_bag(void) {
    int i;
    for (i = 0; i < 7; i++) bag[i] = i;
    for (i = 6; i > 0; i--) swap_int(&bag[i], &bag[rand() % (i + 1)]);
    bag_index = 0;
}

static int next_type(void) {
    int t;
    if (bag_index >= 7) shuffle_bag();
    t = bag[bag_index++];
    return t;
}

static void spawn_piece(void) {
    piece.type = next_type();
    piece.rotation = 0;
    piece.x = 3;
    piece.y = 0;
}

static int collision(int dx, int dy, int dr) {
    int r, c;
    int nx = piece.x + dx;
    int ny = piece.y + dy;
    int nr = (piece.rotation + dr) & 3;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (shapes[piece.type][nr][r][c] == '.') continue;
            if (nx + c < 0 || nx + c >= W || ny + r >= H) return 1;
            if (ny + r >= 0 && board[ny + r][nx + c]) return 1;
        }
    }
    return 0;
}

static void merge_piece(void) {
    int r, c;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (shapes[piece.type][piece.rotation][r][c] != '.' &&
                piece.y + r >= 0 && piece.y + r < H &&
                piece.x + c >= 0 && piece.x + c < W) {
                board[piece.y + r][piece.x + c] =
                    shapes[piece.type][piece.rotation][r][c];
            }
        }
    }
}

static void clear_lines(void) {
    int r, c, y, count = 0;
    for (r = H - 1; r >= 0; r--) {
        int full = 1;
        for (c = 0; c < W; c++) {
            if (!board[r][c]) full = 0;
        }
        if (full) {
            count++;
            for (y = r; y > 0; y--) {
                memcpy(board[y], board[y - 1], W);
            }
            memset(board[0], 0, W);
            r++;
        }
    }
    if (count) {
        lines += count;
        score += (count == 1 ? 100 : count == 2 ? 300 :
                  count == 3 ? 500 : 800);
    }
}

static void reset_game(void) {
    memset(board, 0, sizeof(board));
    bag_index = 7;
    score = 0;
    lines = 0;
    spawn_piece();
}

static void set_cursor(HANDLE h, int x, int y) {
    COORD c = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(h, c);
}

static void hide_cursor(HANDLE h) {
    CONSOLE_CURSOR_INFO info;
    info.dwSize = 100;
    info.bVisible = FALSE;
    SetConsoleCursorInfo(h, &info);
}

static char at(int x, int y) {
    int r, c;
    if (board[y][x]) return board[y][x];
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            if (shapes[piece.type][piece.rotation][r][c] != '.' &&
                piece.x + c == x && piece.y + r == y) {
                return shapes[piece.type][piece.rotation][r][c];
            }
        }
    }
    return '.';
}

static void draw(HANDLE h) {
    int x, y;
    char line[W * 2 + 3];
    set_cursor(h, 0, 0);
    printf("TETRIS  Score: %-6d Lines: %-5d\n", score, lines);
    for (y = 0; y < H; y++) {
        line[0] = '|';
        for (x = 0; x < W; x++) {
            char ch = at(x, y);
            line[1 + x * 2] = ch == '.' ? ' ' : '#';
            line[2 + x * 2] = ch == '.' ? ' ' : '#';
        }
        line[W * 2 + 1] = '|';
        line[W * 2 + 2] = '\0';
        printf("%s\n", line);
    }
    printf("+--------------------+\n");
    printf("A/D move  W rotate  S down  Q quit\n");
}

static int read_key(void) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD count;
    INPUT_RECORD rec;
    int result = 0;
    if (!GetNumberOfConsoleInputEvents(h, &count)) return 0;
    while (count > 0 && PeekConsoleInput(h, &rec, 1, &count) && count > 0) {
        DWORD read;
        if (!ReadConsoleInput(h, &rec, 1, &read)) break;
        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            WORD vk = rec.Event.KeyEvent.wVirtualKeyCode;
            char ch = rec.Event.KeyEvent.uChar.AsciiChar;
            if (ch == 'a' || ch == 'A' || vk == VK_LEFT) result |= 1;
            if (ch == 'd' || ch == 'D' || vk == VK_RIGHT) result |= 2;
            if (ch == 's' || ch == 'S' || vk == VK_DOWN) result |= 4;
            if ((ch == 'w' || ch == 'W' || ch == ' ' || vk == VK_UP) &&
                rec.Event.KeyEvent.wRepeatCount <= 1) {
                result |= 8;
            }
            if (ch == 'q' || ch == 'Q' || vk == VK_ESCAPE) result |= 16;
        }
        if (!GetNumberOfConsoleInputEvents(h, &count)) break;
    }
    return result;
}

static int step(void) {
    int keys = read_key();
    if (keys & 16) return 0;
    if ((keys & 1) && !collision(-1, 0, 0)) piece.x--;
    if ((keys & 2) && !collision(1, 0, 0)) piece.x++;
    if ((keys & 8) && !collision(0, 0, 1)) piece.rotation =
        (piece.rotation + 1) & 3;
    if ((keys & 4) && !collision(0, 1, 0)) {
        piece.y++;
        score++;
    } else if (keys & 4) {
        merge_piece();
        clear_lines();
        spawn_piece();
        if (collision(0, 0, 0)) return -1;
    }
    return 1;
}

int main(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE ih = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    DWORD tick;
    int state = 1;

    if (h == INVALID_HANDLE_VALUE || ih == INVALID_HANDLE_VALUE) return 1;
    if (GetConsoleMode(ih, &mode)) SetConsoleMode(ih, mode & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT));
    if (!validate_shapes()) return 1;
    hide_cursor(h);
    srand((unsigned)time(NULL));
    reset_game();
    tick = GetTickCount();

    while (state == 1) {
        DWORD now = GetTickCount();
        int fall_delay = 500 - (lines / 10) * 30;
        if (fall_delay < 120) fall_delay = 120;

        state = step();
        if (state == 0) break;
        if (state < 0) break;

        if (now - tick >= (DWORD)fall_delay) {
            if (!collision(0, 1, 0)) {
                piece.y++;
            } else {
                merge_piece();
                clear_lines();
                spawn_piece();
                if (collision(0, 0, 0)) state = -1;
            }
            tick = now;
        }
        draw(h);
        Sleep(30);
    }

    set_cursor(h, 0, H + 5);
    if (state < 0) printf("GAME OVER  Score: %d  Lines: %d\n", score, lines);
    else printf("Thanks for playing. Score: %d  Lines: %d\n", score, lines);
    if (GetConsoleMode(ih, &mode)) SetConsoleMode(ih, mode);
    return 0;
}
