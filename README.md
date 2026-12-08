*This project has been created as part of the 42 curriculum by cycolonn, gbenaroc.*

<div align="center">

# ft_irc

**An IRC server written in C++98**

Non-blocking sockets · a single `poll()` loop · tested with HexChat

</div>

---

## Table of contents

- [ft\_irc](#ft_irc)
	- [Table of contents](#table-of-contents)
	- [Description](#description)
	- [Features](#features)
	- [Supported commands](#supported-commands)
		- [Channel modes](#channel-modes)
	- [Instructions](#instructions)
		- [Requirements](#requirements)
		- [Build](#build)
		- [Run](#run)
	- [Usage examples](#usage-examples)
		- [With the reference client (HexChat)](#with-the-reference-client-hexchat)
		- [With netcat](#with-netcat)
		- [Testing partial data](#testing-partial-data)
		- [Channel moderation](#channel-moderation)
	- [Technical choices](#technical-choices)
		- [Classes](#classes)
	- [Project structure](#project-structure)
	- [Resources](#resources)
		- [IRC protocol](#irc-protocol)
		- [Network programming](#network-programming)
		- [Tools used for testing](#tools-used-for-testing)
		- [Use of AI](#use-of-ai)

---

## Description

**ft_irc** is an IRC (Internet Relay Chat) server. IRC is a text-based protocol for real-time messaging: clients connect to a server, choose a nickname, join channels (group conversations) and exchange public or private messages.

The goal of the project is to write a server that a real IRC client can use the way it would use an official IRC server. It covers:

- TCP/IP network programming with sockets (IPv4).
- Handling many clients at the same time, in one process, with **non-blocking** file descriptors and **one single `poll()`** for every operation (accepting, reading, writing).
- Parsing a text protocol: incoming data is buffered until a full line is received, so commands that arrive in several pieces are rebuilt correctly.
- Applying the rules of RFC 1459 / RFC 2812 for the required commands and numeric replies.

The server only talks to clients. Server-to-server communication is not implemented, as the subject forbids it.

---

## Features

- Connection protected by a password.
- Registration with a nickname and a username.
- Channels: any message sent to a channel is forwarded to every other member.
- Private messages between two users.
- Two kinds of users: **regular users** and **channel operators**. The first client to join a channel creates it and becomes its operator.
- Operator commands: `KICK`, `INVITE`, `TOPIC` and `MODE`.
- Clean shutdown on `Ctrl+C`: every socket is closed and all memory is freed. `SIGPIPE` is ignored.

---

## Supported commands

| Command | Syntax | Who can use it |
|---|---|---|
| `PASS` | `PASS <password>` | Everyone, before registration |
| `NICK` | `NICK <nickname>` | Everyone |
| `USER` | `USER <username> 0 * :<realname>` | Everyone, before registration |
| `JOIN` | `JOIN <#channel> [key]` | Registered users |
| `PART` | `PART <#channel> [message]` | Channel members |
| `PRIVMSG` | `PRIVMSG <#channel \| nickname> :<text>` | Registered users (channel members for a channel) |
| `PING` | `PING <token>` | Registered users |
| `QUIT` | `QUIT [:reason]` | Registered users |
| `KICK` | `KICK <#channel> <nickname> [:reason]` | Channel operators |
| `INVITE` | `INVITE <nickname> <#channel>` | Channel operators |
| `TOPIC` | `TOPIC <#channel> [:new topic]` | Members to view. To change: members, or operators only when mode `t` is set |
| `MODE` | `MODE <#channel> <+\|-><mode> [parameter]` | Operators to change, members to view |

> `CAP` (capability negotiation, sent by some clients when they connect) is accepted and ignored.
> > Command names are case-insensitive (`join` works like `JOIN`).

### Channel modes

| Mode | Effect | Parameter |
|---|---|---|
| `i` | Invite-only channel | none |
| `t` | `TOPIC` restricted to channel operators | none |
| `k` | Channel key (password) | `+k <key>` / `-k` |
| `o` | Give / take channel operator privilege | `<nickname>` |
| `l` | User limit | `+l <number>` / `-l` |

Modes are changed one at a time, for example `MODE #general +i`, then `MODE #general +l 10`.

---

## Instructions

### Requirements

- A C++ compiler (`c++`) that supports the C++98 standard
- `make`
- [HexChat](https://hexchat.github.io/), the reference client, to test the server
  (for example `sudo apt install hexchat` on Debian/Ubuntu, `sudo dnf install hexchat` on Fedora/Red Hat)

### Build

```bash
make         # build the ircserv executable
make clean   # remove the object files
make fclean  # remove the object files and the executable
make re      # rebuild from scratch
```

The project is compiled with `-Wall -Wextra -Werror -std=c++98`.

> If you edit a header file (`.hpp`), run `make re`.

### Run

```bash
./ircserv <port> <password>
```

| Argument | Meaning |
|---|---|
| `port` | The port the server listens on (for example `6667`) |
| `password` | The password every client must send with `PASS` |

```bash
./ircserv 6667 mypassword
```

Stop the server with `Ctrl+C`.

---

## Usage examples

### With the reference client (HexChat)

Start HexChat, close the network list, then type in the input bar:

```text
/nick alice
/server 127.0.0.1 6667 mypassword
/join #general
Hello everyone
```

To open a second client, start another HexChat with its own configuration folder: `hexchat -d /tmp/bob`.

### With netcat

```bash
nc 127.0.0.1 6667
```

Then type, one line at a time:

```text
PASS mypassword
NICK alice
USER alice 0 * :Alice
JOIN #general
PRIVMSG #general :Hello everyone
```

> Some versions of `nc` have an option to send `\r\n` at the end of each line (`-C` on some, none on others). The server accepts lines ending with `\n` or with `\r\n`, so no option is needed.

### Testing partial data

Type a command in several pieces and press `Ctrl+D` between them: `com`, `Ctrl+D`, `man`, `Ctrl+D`, `d`, `Enter`. The server waits for the end of the line and rebuilds the full command before running it.

### Channel moderation

```text
MODE #general +i			invite-only channel
INVITE bob #general			let bob in
MODE #general +k secret		set a key
MODE #general +l 5			limit to 5 users
MODE #general +o bob		make bob an operator
TOPIC #general :Welcome		set the topic
KICK #general bob :bye		eject bob
```

---

## Technical choices

- **One `poll()` loop.** The listening socket and every client socket are stored in a `std::vector<struct pollfd>`. `POLLOUT` is watched for a client only when it has data waiting to be sent.
- **One input buffer per client.** Data received with `recv()` is appended to the client's buffer. Each complete line is extracted and executed, so a command split into several packets is handled correctly.
- **One output buffer per client.** Replies are queued and sent when the socket is ready. Only the bytes actually sent are removed from the buffer, so a slow client never blocks the others.
- **Command table.** `CommandHandler` stores each command name in a `std::map` that points to the member function handling it. `execute()` looks the command up in this table instead of using a long chain of `if`. `QUIT` is handled separately, because it deletes the client.
- **Shared checks and named error codes.** `CommandUtils` holds three helpers used by every command: `sendError`, `getMemberChannel` (the channel exists and the client is a member) and `checkOperator`. Error numbers are named constants in `replies.hpp` (for example `ERR_NOSUCHCHANNEL`).
- **No decision based on `errno`** after `recv()` or `send()`: a result less than or equal to zero disconnects the client.
- **Clean disconnection.** When a client leaves (`QUIT`, network error), it is removed from every channel and from every invitation list, the other members are informed, and empty channels are deleted.

### Classes

| Class | Role |
|---|---|
| `Server` | Sockets, the `poll()` loop, clients and channels storage |
| `Client` | Connection and registration state, input and output buffers |
| `Channel` | Members, operators, invited users, topic and modes |
| `CommandHandler` | Parses each line, looks the command up in its command table and calls the matching function |

---

## Project structure

```text
.
├── Makefile
├── README.md
├── inc/
│   ├── Channel.hpp
│   ├── Client.hpp
│   ├── CommandHandler.hpp
│   ├── CommandUtils.hpp
│   ├── Server.hpp
│   ├── colors.hpp
│   ├── mainUtils.hpp
│   └── replies.hpp
└── src/
    ├── Channel.cpp
    ├── Client.cpp
    ├── CmdChannel.cpp
    ├── CmdMessage.cpp
    ├── CmdOperator.cpp
    ├── CmdRegistration.cpp
    ├── CommandHandler.cpp
    ├── CommandUtils.cpp
    ├── Server.cpp
    ├── main.cpp
    └── mainUtils.cpp
```

---

## Resources

### IRC protocol

- [RFC 1459 – Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2812 – Internet Relay Chat: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [Modern IRC Client Protocol](https://modern.ircdocs.horse/)

### Network programming

- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Manual pages: `socket(2)`, `bind(2)`, `listen(2)`, `accept(2)`, `poll(2)`, `recv(2)`, `send(2)`, `fcntl(2)`, `sigaction(2)`

### Tools used for testing

- [HexChat](https://hexchat.readthedocs.io/) (reference client)
- `nc` (netcat)

### Use of AI

AI was used as a learning and review tool, not to write the project in our place:

| Task | How AI helped |
|---|---|
| **Learning** | Step-by-step explanations of the notions needed before coding: TCP/IP, sockets, file descriptors, non-blocking mode, `poll()`, signals, the structure of IRC messages and numeric replies |
| **Debugging** | Understanding bugs found while testing: `\n` versus `\r\n` in the input buffer, a crash caused by using a `poll()` index after a client was removed, iterator invalidation when deleting empty channels |
| **Review** | Checking our code against the subject and the RFC (error codes, message formats), and suggesting test scenarios: partial data, abrupt disconnections, a slow client, memory leaks |
| **Documentation** | Help with writing and formatting this README |

All the code was written, tested and understood by us. Every suggestion was checked before being used.
