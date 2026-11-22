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

#include "server/Server.h"

#include <ws2tcpip.h>

#include <cstdio>

static std::string colorName(Color color)
{
    return (color == WHITE) ? "white" : "black";
}

Server::Server() : listener(INVALID_SOCKET), gameRunning(false)
{
    players[0] = nullptr;
    players[1] = nullptr;
}

Server::~Server()
{
    delete players[0];
    delete players[1];
    if (listener != INVALID_SOCKET) {
        closesocket(listener);
    }
}

bool Server::start(int port)
{
    listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((u_short)port);

    if (bind(listener, (sockaddr*)&address, sizeof(address)) != 0 || listen(listener, 5) != 0) {
        printf("Could not listen on port %d (is another server already running?)\n", port);
        return false;
    }
    printf("Chess server listening on port %d\n", port);

    /* print our ips */
    char hostName[256];
    addrinfo hints = {};
    hints.ai_family = AF_INET;
    addrinfo* list = nullptr;
    if (gethostname(hostName, sizeof(hostName)) == 0 && getaddrinfo(hostName, nullptr, &hints, &list) == 0) {
        for (addrinfo* item = list; item != nullptr; item = item->ai_next) {
            sockaddr_in* ip = (sockaddr_in*)item->ai_addr;
            printf("  players can connect to %s\n", inet_ntoa(ip->sin_addr));
        }
        freeaddrinfo(list);
    }
    printf("Waiting for two players. Press Ctrl+C to stop.\n");
    return true;
}

void Server::run()
{
    while (true) {
        /* wait for a new player or data */
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(listener, &readable);
        for (int i = 0; i < 2; i++) {
            if (players[i] != nullptr) {
                FD_SET(players[i]->connection->getSocket(), &readable);
            }
        }
        if (select(0, &readable, nullptr, nullptr, nullptr) <= 0) {
            printf("select() failed\n");
            return;
        }

        for (int i = 0; i < 2; i++) {
            if (players[i] == nullptr || !FD_ISSET(players[i]->connection->getSocket(), &readable)) {
                continue;
            }
            if (!players[i]->connection->receive()) {
                removePlayer(i);
                continue;
            }
            std::string line;
            while (players[i] != nullptr && players[i]->connection->nextLine(line)) {
                handleLine(i, line);
            }
        }

        if (FD_ISSET(listener, &readable)) {
            acceptPlayer();
        }
    }
}

void Server::acceptPlayer()
{
    SOCKET s = accept(listener, nullptr, nullptr);
    if (s == INVALID_SOCKET) {
        return;
    }

    int index = (players[0] == nullptr) ? 0 : 1;
    if (players[index] != nullptr) {
        /* full */
        Connection extra(s); /* closes when it goes out of scope */
        extra.sendLine("ERROR The server is full.");
        printf("Turned a player away: the server is full\n");
        return;
    }

    Player* player = new Player();
    player->connection = new Connection(s);
    player->wantsRematch = false;
    /* first one gets white */
    Player* other = opponentOf(index);
    player->color = (other != nullptr) ? opposite(other->color) : WHITE;
    players[index] = player;
    printf("A player connected\n");
}

void Server::removePlayer(int index)
{
    Player* player = players[index];
    printf("%s left\n", player->name.empty() ? "A player" : player->name.c_str());
    players[index] = nullptr;

    if (gameRunning) {
        endGame(colorName(opposite(player->color)), "opponent left");
    }
    Player* other = opponentOf(index);
    if (other != nullptr) {
        other->wantsRematch = false;
    }
    delete player->connection;
    delete player;
}

void Server::handleLine(int index, const std::string& line)
{
    std::string command, argument;
    splitFirstWord(line, command, argument);

    if (command == "HELLO") {
        handleHello(index, argument);
    } else if (players[index]->name.empty()) {
        send(index, "ERROR Send HELLO first.");
    } else if (command == "MOVE") {
        handleMove(index, argument);
    } else if (command == "RESIGN") {
        handleResign(index);
    } else if (command == "REMATCH") {
        handleRematch(index);
    } else {
        send(index, "ERROR Unknown message.");
    }
}

void Server::handleHello(int index, const std::string& name)
{
    Player* player = players[index];
    if (!player->name.empty()) {
        send(index, "ERROR You already joined.");
        return;
    }
    player->name = name.substr(0, 20);
    if (player->name.empty()) {
        player->name = "Player";
    }
    printf("%s joined (%s)\n", player->name.c_str(), colorName(player->color).c_str());
    send(index, "WELCOME");
    startGameIfReady();
}

void Server::handleMove(int index, const std::string& moveText)
{
    Player* player = players[index];
    Move move;
    if (!gameRunning) {
        send(index, "ERROR No game in progress.");
    } else if (game.getTurn() != player->color) {
        send(index, "ERROR It is not your turn.");
    } else if (!textToMove(moveText, move) || !game.makeMove(move)) {
        send(index, "ERROR Illegal move: " + moveText);
    } else {
        printf("%s played %s\n", player->name.c_str(), game.getHistory().back().text.c_str());
        send(1 - index, "MOVE " + moveText);

        if (game.getStatus() == CHECKMATE) {
            endGame(colorName(game.getWinner()), "checkmate");
        } else if (game.getStatus() == STALEMATE) {
            endGame("draw", "stalemate");
        }
    }
}

void Server::handleResign(int index)
{
    if (gameRunning) {
        Color color = players[index]->color;
        game.resign(color);
        printf("%s resigned\n", players[index]->name.c_str());
        endGame(colorName(opposite(color)), "resignation");
    }
}

void Server::handleRematch(int index)
{
    Player* player = players[index];
    if (gameRunning || player->wantsRematch) {
        return;
    }
    player->wantsRematch = true;

    Player* other = opponentOf(index);
    if (other != nullptr && other->wantsRematch) {
        /* both want it, swap colors */
        player->color = opposite(player->color);
        other->color = opposite(other->color);
        startGameIfReady();
    } else if (other != nullptr) {
        send(1 - index, "REMATCH");
    }
}

void Server::startGameIfReady()
{
    if (gameRunning || players[0] == nullptr || players[1] == nullptr) {
        return;
    }
    if (players[0]->name.empty() || players[1]->name.empty()) {
        return; /* no HELLO yet */
    }

    game.newGame();
    gameRunning = true;
    for (int i = 0; i < 2; i++) {
        players[i]->wantsRematch = false;
        /* START <color> <opponent> */
        send(i, "START " + colorName(players[i]->color) + " " + players[1 - i]->name);
    }
    printf("Game started\n");
}

void Server::endGame(const std::string& winner, const std::string& reason)
{
    gameRunning = false;
    for (int i = 0; i < 2; i++) {
        send(i, "GAMEOVER " + winner + " " + reason);
    }
    printf("Game over: %s (%s)\n", winner.c_str(), reason.c_str());
}

void Server::send(int index, const std::string& line)
{
    if (players[index] != nullptr) {
        players[index]->connection->sendLine(line);
    }
}

Player* Server::opponentOf(int index)
{
    return players[1 - index];
}
