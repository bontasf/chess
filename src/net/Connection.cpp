/*
 * Copyright (C) 2026 Sebastiano-Florin Bonta
 *
 * This file is part of Chess.
 *
 * Chess is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Chess is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Chess.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "net/Connection.h"

#include <ws2tcpip.h>

Connection::Connection(SOCKET socket) : sock(socket) {}

Connection::~Connection()
{
    closesocket(sock);
}

Connection* Connection::connectTo(const std::string& host, int port, std::string& error)
{
    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* address = nullptr;
    std::string portText = std::to_string(port);
    if (getaddrinfo(host.c_str(), portText.c_str(), &hints, &address) != 0) {
        error = "Could not find the server \"" + host + "\".";
        return nullptr;
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int result = connect(s, address->ai_addr, (int)address->ai_addrlen);
    freeaddrinfo(address);

    if (result != 0) {
        closesocket(s);
        error = "Could not connect to " + host + ":" + portText + ".\nIs the server running?";
        return nullptr;
    }
    return new Connection(s);
}

void Connection::sendLine(const std::string& line)
{
    std::string data = line + "\n";
    size_t sent = 0;
    while (sent < data.size()) {
        int count = send(sock, data.c_str() + sent, (int)(data.size() - sent), 0);
        if (count <= 0) {
            return; /* broken, receive() will notice */
        }
        sent += count;
    }
}

bool Connection::receive()
{
    char data[1024];
    int count = recv(sock, data, sizeof(data), 0);
    if (count > 0) {
        buffer.append(data, count);
        return true;
    }
    if (count == 0) {
        return false; /* closed */
    }
    /* WOULDBLOCK just means no data yet */
    return WSAGetLastError() == WSAEWOULDBLOCK;
}

bool Connection::nextLine(std::string& line)
{
    size_t end = buffer.find('\n');
    if (end == std::string::npos) {
        return false;
    }
    line = buffer.substr(0, end);
    buffer.erase(0, end + 1);
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1); /* windows line endings */
    }
    return true;
}

void splitFirstWord(const std::string& text, std::string& first, std::string& rest)
{
    size_t space = text.find(' ');
    if (space == std::string::npos) {
        first = text;
        rest = "";
    } else {
        first = text.substr(0, space);
        rest = text.substr(space + 1);
    }
}
