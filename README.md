# Lambs & Tigers — C Micro Game

A two-player terminal game written in portable C. Two computers connect over TCP: the host plays the Goats and the joining player plays the Tigers. Windows and Linux can play against each other.

## Build

### Linux (GCC)

```bash
gcc -std=c11 -Wall -Wextra -pedantic main.c -o lambs_tigers
./lambs_tigers
```

### Windows (MinGW-w64)

Open PowerShell or Command Prompt in the project folder:

```powershell
gcc -std=c11 -Wall -Wextra -pedantic main.c -o lambs_tigers.exe -lws2_32
.\lambs_tigers.exe
```

The Windows build links Winsock with `-lws2_32`. Linux uses its system socket library and needs no extra link flag.

## Start a network game

Both computers should initially be connected to the same Wi-Fi or wired local network.

1. Build and run the program on both computers.
2. On the Goat player's computer, choose `H` for Host. It listens on TCP port `50505`.
3. Find the host computer's local IPv4 address:
   - Windows: run `ipconfig` and look for the active adapter's IPv4 Address.
   - Linux: run `hostname -I` or `ip addr`.
4. On the Tiger player's computer, choose `J` for Join and enter the host's IPv4 address.
5. If prompted, allow the program through the host computer's firewall on private/local networks. The firewall must allow inbound TCP port `50505`.

The host is always the Goat player; the joining computer is always the Tiger player. The host validates moves and sends the current board to the joining player.

## Rules and win conditions

- Goats move first and place 15 goats, one per turn, on empty points.
- Once all goats are placed, the Goat player moves one goat to an adjacent empty point.
- Tigers move one adjacent point, or jump over an adjacent goat into the empty point beyond it to capture the goat.
- Horizontal, vertical and diagonal neighbouring points are connected.
- **Goats win** when all three tigers have no legal move.
- **Tigers win** when they capture five goats.

Coordinates are entered as `row column`, such as `2 4`.

## Troubleshooting

- Make sure both computers are on the same local network and use the host's current local IPv4 address.
- Do not enter the Tiger computer's IP address; the Tiger player connects to the Goat player's host.
- If connection fails, check that TCP port `50505` is allowed through the host firewall and that no other program is using it.
- This first version is for a trusted local network. It does not provide encryption, player authentication, or internet relay support.

## Platform notes

The source uses Winsock on Windows and POSIX sockets on Linux. Build the executable separately on each operating system; a Windows executable cannot run natively on Linux and vice versa.
