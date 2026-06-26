# C++ Multiclient TCP Chat

## Overview
simple local multichat system

## Features
- TCP client/server communication
- Multiple concurrent clients
- Thread-per-client server model
- Mutex-protected shared client list
- Username support
- Join/leave notifications
- Newline-delimited message protocol

## Technologies
- C++
- Winsock2
- std::thread
- std::mutex
- std::vector
- std::map

## How to Run
1. Start the server.
2. Start one or more clients.
3. Enter a username.
4. Send messages.
5. Type q to quit.

## Notes
Designed for localhost/LAN testing.
