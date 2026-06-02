#  PHASE-C
### **P**ost-quantum **H**igh **A**ssurance **S**ecure **E**ncryption **C**hat

A multi-client terminal chat system written in **C++** that combines lattice-based post-quantum cryptography, Winsock TCP networking, Trie-powered username autocomplete, and persistent chat history — all running in a colored terminal UI.

## 📋 Table of Contents

- [Overview](#overview)
- [Architecture](#architecture)
- [DSA Components](#dsa-components)
- [Cryptography Deep-Dive](#cryptography-deep-dive)
- [Features](#features)
- [Project Structure](#project-structure)
- [Prerequisites](#prerequisites)
- [Building the Project](#building-the-project)
- [Running PHASE-C](#running-phase-c)
- [Chat Commands](#chat-commands)
- [How the Whisper + Trie Works](#how-the-whisper--trie-works)
- [Chat History](#chat-history)
- [Known Limitations](#known-limitations)

## Overview

PHASE-C is a Data Structures & Algorithms course project that demonstrates how classical DSA concepts — graphs, spanning trees, matrices, and tries — combine to power a real-world networked application. Each connected client runs in its own detached thread; messages are broadcast to all connected peers, with an optional `/whisper` command for private messaging. The server generates lattice-based public/private keypairs on startup using a custom `PostQuantumCrypto` class.

## Architecture

```
┌──────────────────────────────────────────────────┐
│                   server.cpp                     │
│  ┌──────────────┐   ┌──────────────────────────┐ │
│  │ PostQuantum  │   │      ServerUtils          │ │
│  │   Crypto     │   │  ┌────────┐ ┌──────────┐ │ │
│  │ (crypto.cpp) │   │  │ Trie   │ │ clientMap│ │ │
│  │              │   │  │(trie.h)│ │ (mutex)  │ │ │
│  └──────────────┘   │  └────────┘ └──────────┘ │ │
│                     └──────────────────────────┘ │
│  Winsock TCP (port 8080)                         │
│  One thread per client (std::thread::detach)     │
│  FileUtils → chat_history.txt                    │
└────────────────────┬─────────────────────────────┘
                     │  TCP / 127.0.0.1:8080
          ┌──────────┴──────────┐
          │                     │
   ┌──────┴──────┐       ┌──────┴──────┐
   │  client.cpp │  ...  │  client.cpp │
   │  (Alice)    │       │  (Bob)      │
   └─────────────┘       └─────────────┘
```

## DSA Components

| Component | File | Role |
|---|---|---|
| **Lattice Graph** | `crypto.cpp` | Adjacency matrix with random edge weights mod `p`; models the hard lattice problem |
| **Minimum Spanning Tree** | `crypto.cpp` | Prim's algorithm (min-heap priority queue) extracts a spanning tree from the lattice graph |
| **Matrix Multiplication (mod p)** | `crypto.cpp` | Core of key generation and encrypt/decrypt operations |
| **Noise Injection** | `crypto.cpp` | Adds small random perturbations to the public key matrix, simulating LWE (Learning With Errors) hardness |
| **Trie** | `trie.h` | Stores all connected usernames; powers prefix-based autocomplete for `/whisper` |
| **Hash Map** | `server_utils.h` | `unordered_map<SOCKET, string>` maps each client socket to its username |
| **Thread + Mutex** | `server.cpp` | `std::thread` per client, `std::mutex` guarding the shared client map |

## Cryptography Deep-Dive

The `PostQuantumCrypto` class (modulus `p = 101` by default) implements a simplified **Learning With Errors (LWE)** inspired scheme:

### Key Generation (`generateKeys(size)`)

```
1. Build lattice graph G of (size × size) nodes with random weights ∈ [0, p)
2. Extract Minimum Spanning Tree via Prim's algorithm
3. Generate random private key matrix S  (size × size, entries mod p)
4. Compute public key: A = (S × S) mod p
5. Add noise:  A' = A + noise  (noise ∈ {-2, -1, 0, 1, 2})  mod p
```

The noise step makes inverting A' back to S computationally hard — the core of LWE security.

### Encryption

```
ciphertext = plaintext_row_vector × A'  (mod p)
```

### Decryption

```
recovered = ciphertext × S  (mod p)
```

> **Note:** This is an educational approximation of LWE-based cryptography. The noise recovery step works with small plaintext vectors and is not hardened against timing attacks or large-scale cryptanalysis. It is not suitable for production use.

## Features

- **Multi-client TCP server** — accepts unlimited concurrent clients, each handled in a detached thread
- **Colored terminal UI** — ANSI escape codes for green (sent), blue (received), red (disconnect), cyan (system)
- **Global broadcast** — every message is forwarded to all other connected clients with the sender's name prepended
- **`/whisper` private messaging** — direct message to a named peer; sender receives a delivery confirmation
- **Trie autocomplete on `/whisper`** — if the target username isn't found, the Trie suggests similar names by prefix match
- **Persistent chat log** — every message is appended to `chat_history.txt` on the server
- **Post-quantum key generation** — server generates a lattice-based keypair on startup (modulus 101, size 3)
- **`exit` command** — client types `exit` to disconnect cleanly

## Project Structure

```
Post-Quantum-High-Assurance-Secure-Encryption/
├── server.cpp          # TCP server: accepts clients, broadcasts, handles /whisper
├── client.cpp          # TCP client: connects, sends messages, receives in a thread
├── crypto.cpp          # PostQuantumCrypto: lattice graph, MST, LWE-style keygen
├── crypto.h            # PostQuantumCrypto class declaration
├── trie.h              # Trie: insert, remove, autocomplete (prefix search)
├── server_utils.cpp    # ServerUtils: register/remove clients, Trie integration
├── server_utils.h      # ServerUtils class declaration
├── file_utils.h        # FileUtils: appendToFile helper for chat_history.txt
└── README.md
```

## Prerequisites

- **Windows** (uses Winsock2 — `ws2_32.lib`)
- **MinGW-w64** or **MSVC** (any C++17-capable compiler)
- No third-party libraries required

## Building the Project

### MinGW (g++)

Open two terminal windows in the project root.

**Compile the server:**
```bash
g++ server.cpp crypto.cpp server_utils.cpp -o server.exe -lws2_32 -std=c++17
```

**Compile the client:**
```bash
g++ client.cpp -o client.exe -lws2_32 -std=c++17
```

### MSVC (Developer Command Prompt)

```cmd
cl server.cpp crypto.cpp server_utils.cpp /EHsc /std:c++17 /Fe:server.exe ws2_32.lib
cl client.cpp /EHsc /std:c++17 /Fe:client.exe ws2_32.lib
```

## Running PHASE-C

**Step 1 — Start the server** (in one terminal):
```bash
./server.exe
```

The server prints its ASCII banner, generates post-quantum keys, and begins listening on port `8080`.

**Step 2 — Connect clients** (one terminal per client):
```bash
./client.exe
```

Each client is prompted for a display name on launch. Open as many client terminals as you like — all on the same machine via `127.0.0.1:8080`.

**Expected server output:**
```
[+] New Client Connected: Alice
------------------------------------------------------------
[+] New Client Connected: Bob
------------------------------------------------------------
[Alice]: Hello everyone!
[Bob]: /whisper Alice Hey, private message!
```

## Chat Commands

| Command | Description | Example |
|---|---|---|
| `<message>` | Broadcast to all connected clients | `Hello everyone!` |
| `/whisper <name> <message>` | Send a private message to a specific user | `/whisper Bob Hey there` |
| `exit` | Disconnect from the server cleanly | `exit` |

## How the Whisper + Trie Works

When a client sends `/whisper TargetName Message`:

1. The server parses the target name and message from the command string
2. It searches the live client map for an exact username match
3. **If found:** sends the private message to the target socket and a confirmation to the sender
4. **If not found:** queries the **Trie** with the given prefix via `autocomplete(targetName)` and returns name suggestions to the sender

```
[You]: /whisper Alce Hello
Server → You: User 'Alce' not found. Did you mean: Alice?
```

Every time a client connects, their name is `insert()`ed into the Trie. On disconnect, it is `remove()`d, keeping suggestions accurate in real time.

## Chat History

All messages are appended to `chat_history.txt` in the server's working directory in the format:

```
Alice: Hello everyone!
Bob: How is everyone doing?
Alice: Great, thanks!
```

The file is created automatically on first message and grows with each session. It is never cleared between runs, providing a persistent log.

## Known Limitations

- **Windows only** — uses Winsock2; porting to Linux/macOS requires replacing `winsock2.h` with POSIX sockets (`sys/socket.h`, `arpa/inet.h`)
- **LAN/local only** — client hardcodes `127.0.0.1`; change `inet_addr("127.0.0.1")` in `client.cpp` for remote connections
- **Educational crypto** — the `PostQuantumCrypto` class demonstrates LWE concepts but does not implement a NIST-approved PQC algorithm (e.g. CRYSTALS-Kyber). Messages are transmitted in plaintext over the socket; the crypto layer is server-side key generation only
- **No message framing** — uses fixed 1024-byte buffers; very long messages will be truncated

---

*Data Structures & Algorithms course project — PHASE-C: Post-quantum High Assurance Secure Encryption Chat*
