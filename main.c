#include <stdio.h>
#include <stdlib.h>

#define SIZE 5
#define POINTS (SIZE * SIZE)
#define TOTAL_GOATS 15
#define TIGERS 3
#define WIN_CAPTURES 5

static char board[POINTS];
static const int tiger_start[TIGERS] = {0, 4, 22};
static int goats_placed;
static int goats_captured;
static int goat_turn = 1;

static int inside(int r, int c) {
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE;
}

static int adjacent(int from, int to) {
    int dr = abs(from / SIZE - to / SIZE);
    int dc = abs(from % SIZE - to % SIZE);
    return dr <= 1 && dc <= 1 && dr + dc > 0;
}

/* Read and discard the rest of the current input line. */
static void flush_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

static void initialise(void) {
    int i;
    for (i = 0; i < POINTS; ++i) board[i] = '.';
    for (i = 0; i < TIGERS; ++i) board[tiger_start[i]] = 'T';
    goats_placed = 0;
    goats_captured = 0;
    goat_turn = 1;
}

static void draw_board(void) {
    int r, c;

    printf("\n             LAMBS & TIGERS\n\n");
    printf("          1   2   3   4   5\n");
    for (r = 0; r < SIZE; ++r) {
        printf("       %d  ", r + 1);
        for (c = 0; c < SIZE; ++c) {
            printf("%c", board[r * SIZE + c]);
            if (c < SIZE - 1) printf("---");
        }
        printf("\n");
        if (r < SIZE - 1) {
            printf("          | \\ | / | \\ | / |\n");
        }
    }
    printf("\n  T = Tiger   G = Goat   . = Empty point\n");
    printf("  Goats placed: %d/%d   Goats captured: %d/%d\n",
           goats_placed, TOTAL_GOATS, goats_captured, WIN_CAPTURES);
}

static void show_instructions(void) {
    int ch;

    printf("============================================\n");
    printf("              LAMBS & TIGERS\n");
    printf("============================================\n\n");
    printf("A two-player strategy game played in the terminal.\n\n");
    printf("HOW TO WIN AND LOSE\n");
    printf("  GOAT PLAYER WINS: Trap all three tigers so none has a\n");
    printf("    legal move. The tiger player then loses.\n");
    printf("  TIGER PLAYER WINS: Capture five goats. The goat player\n");
    printf("    then loses.\n");
    printf("  A game ends immediately when either win condition is met.\n\n");
    printf("RULES\n");
    printf("  1. Three tigers are placed on the board at the start.\n");
    printf("  2. The goat player moves first and places one goat on\n");
    printf("     any empty point per turn, until all 15 are placed.\n");
    printf("  3. After all goats are placed, the goat player moves\n");
    printf("     one goat by one adjacent point to an empty point.\n");
    printf("  4. A tiger may move one adjacent point to an empty point.\n");
    printf("     It may instead jump over an adjacent goat into the\n");
    printf("     empty point immediately beyond it to capture that goat.\n");
    printf("  5. Horizontal, vertical and diagonal neighbouring points\n");
    printf("     are connected on this 5 x 5 board.\n\n");
    printf("HOW TO ENTER MOVES\n");
    printf("  Enter coordinates as: row column\n");
    printf("  Example: 2 4 means row 2, column 4.\n");
    printf("  For a move, enter the source coordinates, then the target.\n\n");
    printf("Press ENTER to start the game...");
    ch = getchar();
    if (ch != '\n' && ch != EOF) flush_line();
}

static int read_point(const char *prompt) {
    int row, col;

    printf("%s (row col): ", prompt);
    if (scanf("%d %d", &row, &col) != 2) {
        flush_line();
        return -1;
    }
    flush_line();

    if (!inside(row - 1, col - 1)) return -1;
    return (row - 1) * SIZE + (col - 1);
}

static int tiger_can_capture(int from, int to, int *captured_point) {
    int r1 = from / SIZE, c1 = from % SIZE;
    int r2 = to / SIZE, c2 = to % SIZE;
    int dr = r2 - r1, dc = c2 - c1;
    int middle_r, middle_c, middle;

    if (!((abs(dr) == 2 && dc == 0) ||
          (abs(dc) == 2 && dr == 0) ||
          (abs(dr) == 2 && abs(dc) == 2))) {
        return 0;
    }

    middle_r = r1 + dr / 2;
    middle_c = c1 + dc / 2;
    if (!inside(middle_r, middle_c)) return 0;

    middle = middle_r * SIZE + middle_c;
    if (board[middle] != 'G' || board[to] != '.') return 0;

    *captured_point = middle;
    return 1;
}

static int tiger_has_move(void) {
    int from, to, captured;

    for (from = 0; from < POINTS; ++from) {
        if (board[from] != 'T') continue;

        for (to = 0; to < POINTS; ++to) {
            if (board[to] != '.' || from == to) continue;
            if (adjacent(from, to)) return 1;
            if (tiger_can_capture(from, to, &captured)) return 1;
        }
    }
    return 0;
}

static int goat_turn_action(void) {
    int from, to;

    if (goats_placed < TOTAL_GOATS) {
        to = read_point("Place a goat");
        if (to < 0 || board[to] != '.') {
            printf("Invalid placement: choose an empty point from 1 to 5.\n");
            return 0;
        }
        board[to] = 'G';
        ++goats_placed;
        return 1;
    }

    from = read_point("Move goat from");
    to = read_point("Move goat to");
    if (from < 0 || to < 0 || board[from] != 'G' ||
        board[to] != '.' || !adjacent(from, to)) {
        printf("Invalid goat move. Choose a goat and an adjacent empty point.\n");
        return 0;
    }

    board[to] = 'G';
    board[from] = '.';
    return 1;
}

static int tiger_turn_action(void) {
    int from, to, captured;

    from = read_point("Select tiger");
    to = read_point("Move tiger to");
    if (from < 0 || to < 0 || board[from] != 'T') {
        printf("Invalid selection: choose a tiger and valid coordinates.\n");
        return 0;
    }

    if (tiger_can_capture(from, to, &captured)) {
        board[to] = 'T';
        board[from] = '.';
        board[captured] = '.';
        ++goats_captured;
        printf("A goat has been captured!\n");
        return 1;
    }

    if (board[to] == '.' && adjacent(from, to)) {
        board[to] = 'T';
        board[from] = '.';
        return 1;
    }

    printf("Invalid tiger move. Move one step or jump over a goat to capture.\n");
    return 0;
}

int main(void) {
    initialise();
    show_instructions();

    for (;;) {
        draw_board();

        if (goat_turn) {
            printf("\n--- GOAT PLAYER'S TURN ---\n");
            if (!goat_turn_action()) continue;
        } else {
            printf("\n--- TIGER PLAYER'S TURN ---\n");
            if (!tiger_turn_action()) continue;
        }

        if (goats_captured >= WIN_CAPTURES) {
            draw_board();
            printf("\nTIGERS WIN! Five goats have been captured.\n");
            break;
        }

        goat_turn = !goat_turn;

        if (goats_placed == TOTAL_GOATS && !tiger_has_move()) {
            draw_board();
            printf("\nGOATS WIN! All three tigers are trapped.\n");
            break;
        }

        printf("\nPress ENTER for the next turn...");
        (void)getchar();
    }

    printf("\nThanks for playing!\n");
    return 0;
}
