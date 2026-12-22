/*
 * Lambs & Tigers - two-computer TCP version
 * Host always plays Goats; Join always plays Tigers.
 * Build: Linux/macOS: gcc main.c -o lambs_tigers
 *        Windows (MinGW): gcc main.c -o lambs_tigers.exe -lws2_32
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define CLOSE_SOCKET closesocket
#define SOCKET_ERROR_VALUE SOCKET_ERROR
#else
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
typedef int socket_t;
#define CLOSE_SOCKET close
#define SOCKET_ERROR_VALUE (-1)
#endif

#define SIZE 5
#define POINTS 25
#define TOTAL_GOATS 15
#define TIGERS 3
#define WIN_CAPTURES 5
#define PORT 50505
#define BUFFER_SIZE 256

static char board[POINTS];
static const int tiger_start[TIGERS] = {0, 4, 22};
static int goats_placed, goats_captured;

enum { PLAYING = 0, GOATS_WON = 1, TIGERS_WON = 2 };

static int inside(int r, int c) { return r >= 0 && r < SIZE && c >= 0 && c < SIZE; }
static int adjacent(int a, int b) {
    int dr = abs(a / SIZE - b / SIZE), dc = abs(a % SIZE - b % SIZE);
    return dr <= 1 && dc <= 1 && dr + dc > 0;
}
static void flush_line(void) { int ch; while ((ch = getchar()) != '\n' && ch != EOF) {} }

static void initialise(void) {
    int i;
    for (i = 0; i < POINTS; ++i) board[i] = '.';
    for (i = 0; i < TIGERS; ++i) board[tiger_start[i]] = 'T';
    goats_placed = goats_captured = 0;
}

static void draw_board(void) {
    int r, c;
    printf("\n             LAMBS & TIGERS\n\n          1   2   3   4   5\n");
    for (r = 0; r < SIZE; ++r) {
        printf("       %d  ", r + 1);
        for (c = 0; c < SIZE; ++c) {
            printf("%c", board[r * SIZE + c]);
            if (c < SIZE - 1) printf("---");
        }
        printf("\n");
        if (r < SIZE - 1) printf("          | \\ | / | \\ | / |\n");
    }
    printf("\n  T = Tiger   G = Goat   . = Empty point\n");
    printf("  Goats placed: %d/%d   Goats captured: %d/%d\n",
           goats_placed, TOTAL_GOATS, goats_captured, WIN_CAPTURES);
}

static void instructions(void) {
    printf("============================================\n              LAMBS & TIGERS\n============================================\n\n");
    printf("Two players connect from separate computers over a network.\n");
    printf("HOST is the GOAT player. JOIN is the TIGER player.\n\n");
    printf("WINNING AND LOSING\n");
    printf("  GOATS win by trapping all three tigers so none can move.\n");
    printf("  TIGERS win by capturing five goats. The other player loses.\n\n");
    printf("RULES\n");
    printf("  1. Three tigers start on the board. Goats take the first turn.\n");
    printf("  2. Goats place one goat on any empty point per turn, until 15 are placed.\n");
    printf("  3. After all goats are placed, goats move one adjacent step to an empty point.\n");
    printf("  4. Tigers move one adjacent step, or jump over an adjacent goat\n");
    printf("     into the empty point immediately beyond it to capture that goat.\n");
    printf("  5. Horizontal, vertical and diagonal neighbours are connected.\n\n");
    printf("Enter coordinates as row column (for example: 2 4).\n");
    printf("For a move, enter the source point and then the destination point.\n\n");
}

static int read_point(const char *prompt) {
    int r, c;
    printf("%s (row col): ", prompt);
    if (scanf("%d %d", &r, &c) != 2) { flush_line(); return -1; }
    flush_line();
    if (!inside(r - 1, c - 1)) return -1;
    return (r - 1) * SIZE + c - 1;
}

static int tiger_capture(int from, int to, int *middle_out) {
    int dr = to / SIZE - from / SIZE, dc = to % SIZE - from % SIZE;
    int mr, mc, middle;
    if (!((abs(dr) == 2 && dc == 0) || (abs(dc) == 2 && dr == 0) ||
          (abs(dr) == 2 && abs(dc) == 2))) return 0;
    mr = from / SIZE + dr / 2; mc = from % SIZE + dc / 2;
    if (!inside(mr, mc) || board[to] != '.') return 0;
    middle = mr * SIZE + mc;
    if (board[middle] != 'G') return 0;
    *middle_out = middle;
    return 1;
}

static int tiger_has_move(void) {
    int a, b, middle;
    for (a = 0; a < POINTS; ++a) if (board[a] == 'T')
        for (b = 0; b < POINTS; ++b) if (board[b] == '.')
            if (adjacent(a, b) || tiger_capture(a, b, &middle)) return 1;
    return 0;
}

static int apply_goat(int from, int to) {
    if (to < 0 || to >= POINTS || board[to] != '.') return 0;
    if (goats_placed < TOTAL_GOATS) {
        board[to] = 'G'; ++goats_placed; return 1;
    }
    if (from < 0 || from >= POINTS || board[from] != 'G' || !adjacent(from, to)) return 0;
    board[from] = '.'; board[to] = 'G'; return 1;
}

static int apply_tiger(int from, int to) {
    int middle;
    if (from < 0 || from >= POINTS || to < 0 || to >= POINTS || board[from] != 'T') return 0;
    if (tiger_capture(from, to, &middle)) {
        board[from] = '.'; board[to] = 'T'; board[middle] = '.'; ++goats_captured; return 1;
    }
    if (board[to] == '.' && adjacent(from, to)) {
        board[from] = '.'; board[to] = 'T'; return 1;
    }
    return 0;
}

static int game_result(void) {
    if (goats_captured >= WIN_CAPTURES) return TIGERS_WON;
    if (goats_placed == TOTAL_GOATS && !tiger_has_move()) return GOATS_WON;
    return PLAYING;
}

static int send_all(socket_t s, const char *data, int length) {
    int sent = 0;
    while (sent < length) {
        int n = send(s, data + sent, length - sent, 0);
        if (n <= 0) return 0;
        sent += n;
    }
    return 1;
}
static int send_line(socket_t s, const char *line) {
    return send_all(s, line, (int)strlen(line));
}
static int receive_line(socket_t s, char *buffer, int capacity) {
    int used = 0;
    while (used < capacity - 1) {
        char ch; int n = recv(s, &ch, 1, 0);
        if (n <= 0) return 0;
        if (ch == '\n') break;
        buffer[used++] = ch;
    }
    buffer[used] = '\0';
    return 1;
}

static void send_state(socket_t peer, int turn, int result) {
    char line[BUFFER_SIZE];
    char cells[POINTS + 1];
    memcpy(cells, board, POINTS);
    cells[POINTS] = '\0';
    snprintf(line, sizeof(line), "STATE %d %d %d %s %s\n", goats_placed,
             goats_captured, turn, result == GOATS_WON ? "GOATS" :
             result == TIGERS_WON ? "TIGERS" : "PLAYING", cells);
    (void)send_line(peer, line);
}

#ifdef _WIN32
static int network_startup(void) { WSADATA data; return WSAStartup(MAKEWORD(2, 2), &data) == 0; }
#else
static int network_startup(void) { return 1; }
#endif

static socket_t host_game(void) {
    socket_t server, peer;
    struct sockaddr_in address;
    int reuse = 1;
    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == SOCKET_ERROR_VALUE) { printf("Could not create server socket.\n"); return (socket_t)-1; }
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse));
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET; address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);
    if (bind(server, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR_VALUE ||
        listen(server, 1) == SOCKET_ERROR_VALUE) {
        printf("Could not open port %d. Check firewall or whether the port is already in use.\n", PORT);
        CLOSE_SOCKET(server); return (socket_t)-1;
    }
    printf("Hosting on port %d. Waiting for the Tiger player to join...\n", PORT);
    peer = accept(server, NULL, NULL);
    CLOSE_SOCKET(server);
    if (peer == SOCKET_ERROR_VALUE) { printf("Connection failed.\n"); return (socket_t)-1; }
    printf("Tiger player connected! You are the Goat player.\n");
    return peer;
}

static socket_t join_game(const char *ip) {
    socket_t peer;
    struct sockaddr_in address;
    peer = socket(AF_INET, SOCK_STREAM, 0);
    if (peer == SOCKET_ERROR_VALUE) { printf("Could not create socket.\n"); return (socket_t)-1; }
    memset(&address, 0, sizeof(address)); address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    if (inet_pton(AF_INET, ip, &address.sin_addr) != 1 ||
        connect(peer, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR_VALUE) {
        printf("Could not connect to %s:%d. Check the IP, network and firewall.\n", ip, PORT);
        CLOSE_SOCKET(peer); return (socket_t)-1;
    }
    printf("Connected! You are the Tiger player.\n");
    return peer;
}

static void host_loop(socket_t peer) {
    int turn = 1, result = PLAYING;
    char line[BUFFER_SIZE];
    while (result == PLAYING) {
        draw_board();
        send_state(peer, turn, result);
        if (turn) {
            int from = -1, to;
            printf("\n--- YOUR TURN: GOATS (HOST) ---\n");
            if (goats_placed < TOTAL_GOATS) {
                to = read_point("Place a goat");
                if (!apply_goat(-1, to)) { printf("Invalid placement. Choose an empty point.\n"); continue; }
            } else {
                from = read_point("Move goat from"); to = read_point("Move goat to");
                if (!apply_goat(from, to)) { printf("Invalid goat move. Choose a goat and adjacent empty point.\n"); continue; }
            }
        } else {
            int from, to;
            printf("\nWaiting for Tiger player's move...\n");
            if (!receive_line(peer, line, sizeof(line)) || sscanf(line, "%d %d", &from, &to) != 2) {
                printf("Tiger player disconnected. Game stopped.\n"); return;
            }
            if (!apply_tiger(from, to)) {
                send_line(peer, "INVALID\n");
                printf("Tiger player sent an invalid move. Waiting for another move.\n");
                continue;
            }
        }
        result = game_result();
        turn = !turn;
    }
    draw_board();
    printf("\n%s WIN!\n", result == GOATS_WON ? "GOATS" : "TIGERS");
    send_state(peer, turn, result);
}

static void join_loop(socket_t peer) {
    char line[BUFFER_SIZE], status[16], cells[POINTS + 1];
    int gp, gc, turn;
    for (;;) {
        if (!receive_line(peer, line, sizeof(line))) { printf("Host disconnected.\n"); return; }
        if (sscanf(line, "STATE %d %d %d %15s %25s", &gp, &gc, &turn, status, cells) != 5) {
            printf("Received an invalid game update.\n"); return;
        }
        memcpy(board, cells, POINTS); goats_placed = gp; goats_captured = gc;
        draw_board();
        if (strcmp(status, "GOATS") == 0) { printf("\nGOATS WIN! You (Tigers) lose.\n"); return; }
        if (strcmp(status, "TIGERS") == 0) { printf("\nTIGERS WIN! You (Tigers) win.\n"); return; }
        if (turn) {
            printf("\nWaiting for Goat player's move...\n");
            continue;
        }
        for (;;) {
            int from = read_point("Select tiger"), to = read_point("Move tiger to");
            char move[64];
            if (from < 0 || to < 0 || board[from] != 'T') {
                printf("Invalid selection. Try again.\n"); continue;
            }
            snprintf(move, sizeof(move), "%d %d\n", from, to);
            if (!send_line(peer, move)) { printf("Could not send move.\n"); return; }
            if (!receive_line(peer, line, sizeof(line))) { printf("Host disconnected.\n"); return; }
            if (strcmp(line, "INVALID") == 0) {
                printf("That move is not legal. Try again.\n");
                if (!receive_line(peer, line, sizeof(line))) { printf("Host disconnected.\n"); return; }
                if (sscanf(line, "STATE %d %d %d %15s %25s", &gp, &gc, &turn, status, cells) != 5) {
                    printf("Received an invalid game update.\n"); return;
                }
                memcpy(board, cells, POINTS); goats_placed = gp; goats_captured = gc;
                draw_board();
                continue;
            }
            if (sscanf(line, "STATE %d %d %d %15s %25s", &gp, &gc, &turn, status, cells) == 5) {
                memcpy(board, cells, POINTS); goats_placed = gp; goats_captured = gc;
                draw_board();
                if (strcmp(status, "GOATS") == 0) { printf("\nGOATS WIN! You (Tigers) lose.\n"); return; }
                if (strcmp(status, "TIGERS") == 0) { printf("\nTIGERS WIN! You (Tigers) win.\n"); return; }
                break;
            }
        }
    }
}

int main(void) {
    char choice[16], ip[64];
    socket_t peer = (socket_t)-1;
    instructions();
    if (!network_startup()) { printf("Network startup failed.\n"); return 1; }
    printf("Choose mode: (H)ost as Goats or (J)oin as Tigers: ");
    if (scanf("%15s", choice) != 1) return 1;
    flush_line();
    if (choice[0] == 'H' || choice[0] == 'h') {
        initialise(); peer = host_game();
        if (peer != (socket_t)-1) host_loop(peer);
    } else if (choice[0] == 'J' || choice[0] == 'j') {
        printf("Enter the Host computer's local IP address: ");
        if (scanf("%63s", ip) != 1) return 1;
        peer = join_game(ip);
        if (peer != (socket_t)-1) join_loop(peer);
    } else {
        printf("Please choose H or J.\n");
    }
    if (peer != (socket_t)-1) CLOSE_SOCKET(peer);
#ifdef _WIN32
    WSACleanup();
#endif
    printf("\nThanks for playing!\n");
    return 0;
}
