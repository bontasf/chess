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

#pragma once

#include <winsock2.h>

#include <string>

const int DEFAULT_PORT = 5555;

/* line based tcp. recv can give half a line so we buffer */
class Connection {
public:
    explicit Connection(SOCKET socket);
    ~Connection(); /* closes the socket */

    /* no copying */
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    /* nullptr + error if it fails */
    static Connection* connectTo(const std::string& host, int port, std::string& error);

    SOCKET getSocket() const { return sock; }

    void sendLine(const std::string& line);
    /* false if closed */
    bool receive();
    /* false if no full line yet */
    bool nextLine(std::string& line);

private:
    SOCKET sock;
    std::string buffer;
};

/* "MOVE e2e4" -> "MOVE", "e2e4" */
void splitFirstWord(const std::string& text, std::string& first, std::string& rest);
