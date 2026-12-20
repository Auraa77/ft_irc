*This project has been created as part of the 42 curriculum by framanan, arakoto2, merazafi.*

# ft_irc

## Description

`ircserv` is a standalone IRC server written in C++98. It lets multiple users
register with a password, chat privately, join channels and moderate them.
The reference client is **Irssi**. The project does not implement an IRC client
or server-to-server links.

## Instructions

Use a POSIX system with `make` and `c++`. No third-party server libraries are
required. From the repository root:

```sh
make
./ircserv 6667 secret
```

Usage: `./ircserv <port> <password>`. Choose a decimal port from 1 to 65535
and a nonempty password. The server listens on all IPv4 interfaces. Connections
are unencrypted: use a test password on a trusted network. Stop with Ctrl+C.
`make clean` removes objects and dependency files, `make fclean` also removes
`ircserv`, and `make re` rebuilds it.

### Irssi

Start `irssi` and enter:

```text
/connect -notls 127.0.0.1 6667 secret Alice
/join #demo
```

### Netcat

Run `nc 127.0.0.1 6667` in a second terminal. Type each line and press Enter:

```text
PASS secret
NICK Bob
USER bob 0 * :Bob Example
JOIN #demo
PRIVMSG Alice :Private message
PRIVMSG #demo :Hello everyone
```

Registration produces `001`. The first user in a new room becomes an operator
(`@` in `353`). Channel messages go to every other member. Try `PING :test`
in fragments using Ctrl+D between fragments, then press Enter. Only one PONG
should arrive. Other clients can chat while the command is incomplete.

### Channel controls

The following are raw IRC commands for netcat. In Irssi use `/quote` followed
by the raw command. Use `NAMES #demo` to inspect privileges, `MODE #demo` to
query the modes, and `TOPIC #demo` to read the topic.

| Command | Effect |
| --- | --- |
| `MODE #demo +i` / `-i` | Require or stop requiring a one-use invitation |
| `INVITE Carol #demo` | Invite a connected user |
| `MODE #demo +t` / `-t` | Restrict topic changes to operators (default) or allow members |
| `TOPIC #demo :Study group` | Change the topic; use a lone `:` to clear it |
| `MODE #demo +k orange` / `-k` | Require `JOIN #demo orange` or remove the key |
| `MODE #demo +l 3` / `-l` | Limit membership or remove the limit |
| `MODE #demo +o Bob` / `-o Bob` | Grant or revoke operator privileges |
| `KICK #demo Bob :Reason` | Remove a member |
| `PART #demo` / `QUIT :Bye` | Leave a channel or disconnect |

Only operators may issue KICK, INVITE or mode changes. Try these as Bob before
granting `+o`: expect `482`. Empty rooms are removed. When the last operator
leaves, the oldest remaining active member becomes an operator.

### Bonus

The built-in `HelpBot` accepts `/msg HelpBot help`, `ping`, `whoami`, and
`echo <text>` as private messages. Its nickname is reserved.

For file transfer, use two Irssi clients. Alice runs `/dcc send Bob /absolute/path/to/file`
and Bob accepts with `/dcc get Alice`. Only accept trusted offers. The server
relays CTCP negotiation in IRC messages; file bytes travel directly between
clients. Their IP addresses and DCC ports must be reachable. For two local
sessions set `/set dcc_own_ip 127.0.0.1` and use a separate download directory.

## Network design

`Server/Server.cpp` uses one `poll()` loop for the listener and all clients.
Sockets are non-blocking. Each readable client accumulates fragments until LF
or CRLF. IRC lines allow 510 payload bytes plus CRLF. Writes are queued and
partial sends retain their offset. A slow reader can buffer up to 16 MiB of
unsent data before disconnection. To test recovery, suspend a netcat client
with Ctrl+Z, send numbered messages from another member, then resume with `fg`.

## Resources

- [RFC 2812: IRC client protocol](https://www.rfc-editor.org/rfc/rfc2812)
- [RFC 2811: IRC channel management](https://www.rfc-editor.org/rfc/rfc2811)
- [Modern IRC client protocol](https://modern.ircdocs.horse/)
- [POSIX poll](https://pubs.opengroup.org/onlinepubs/9699919799/functions/poll.html)
- [Irssi documentation](https://irssi.org/documentation/)

AI was used to implement the socket loop, parser, registration, messaging,
channel permissions and modes, bot, Makefile and documentation. It also helped
design and run local integration tests for fragmentation, disconnects, slow
readers, client compatibility and file transfer.
