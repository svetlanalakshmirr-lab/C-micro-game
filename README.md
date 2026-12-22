# Lambs & Tigers — C Micro Game

A two-player terminal game written in C. Two computers connect over TCP: the host plays the Goats and the joining player plays the Tigers.

## Build

### Linux / macOS

```bash
gcc -Wall -Wextra -pedantic main.c -o lambs_tigers
./lambs_tigers
```

### Windows (MinGW-w64)

```bash
gcc -Wall -Wextra -pedantic main.c -o lambs_tigers.exe -lws2_32
lambs_tigers.exe
```

## Play over the same Wi-Fi / local network

1. Build and run the program on both computers.
2. On the Goat player's computer, choose **H** for Host. It waits for the other player on TCP port **50505**.
3. Find the host computer's local IPv4 address (for example, using `ipconfig` on Windows or `ip addr` on Linux).
4. On the Tiger player's computer, choose **J** for Join and enter the host's local IPv4 address.
5. If the host computer's firewall asks, allow the program to accept a connection on private/local networks.

The host is always the Goat player; the joining computer is always the Tiger player. Both screens show the shared board after moves.

## Rules and win conditions

- Goats move first and place 15 goats, one per turn, on empty points.
- Once all goats are placed, the Goat player moves one goat to an adjacent empty point.
- Tigers move one adjacent point, or jump over an adjacent goat into the empty point beyond it to capture the goat.
- Horizontal, vertical and diagonal neighbouring points are connected.
- **Goats win** when all three tigers have no legal move.
- **Tigers win** when they capture five goats.

Coordinates are entered as `row column`, such as `2 4`.

## Notes

This first network version is intended for two computers on the same local network. It uses TCP port 50505. Internet play across different networks would need router/firewall configuration or a relay service.
