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

#include "core/Game.h"
#include "net/Connection.h"

#include <string>

struct Player {
    Connection* connection;
    std::string name; /* empty until HELLO */
    Color color;
    bool wantsRematch;
};

/* one game, two players. server checks moves too so nobody cheats */
class Server {
public:
    Server();
    ~Server();

    bool start(int port);
    /* forever */
    void run();

private:
    void acceptPlayer();
    void removePlayer(int index);
    void handleLine(int index, const std::string& line);

    void handleHello(int index, const std::string& name);
    void handleMove(int index, const std::string& moveText);
    void handleResign(int index);
    void handleRematch(int index);

    void startGameIfReady();
    void endGame(const std::string& winner, const std::string& reason);

    void send(int index, const std::string& line);
    Player* opponentOf(int index);

    SOCKET listener;
    Player* players[2]; /* nullptr = free */
    Game game;
    bool gameRunning;
};
