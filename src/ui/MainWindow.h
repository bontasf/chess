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
#include "ui/BoardView.h"
#include "ui/OnlineDialog.h"
#include "ui/SidePanel.h"

#include <windows.h>

#include <string>

enum OnlineState {
    OFFLINE, /* local game */
    WAITING, /* waiting for opponent */
    PLAYING,
    FINISHED /* game over, rematch possible */
};

class MainWindow {
public:
    MainWindow(HINSTANCE instance);
    ~MainWindow();

    bool create();
    int run();
    /* dialog or command line */
    void connectToServer(const OnlineSettings& newSettings);

private:
    static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void createControls();
    void onPaint();
    void onCommand(int id);
    void onSocketEvent(LPARAM lParam);
    void onServerMessage(const std::string& line);

    void playMove(const Move& move);
    bool canMoveNow() const;
    void leaveServer(const std::string& notice);
    void getStatusText(std::string& title, std::string& subtitle) const;

    /* call after any change */
    void refresh();
    void updateMoveList();
    void updateButtons();

    static MainWindow* instance; /* for windowProcedure */

    HINSTANCE appInstance;
    HWND window;
    HACCEL shortcuts;
    HFONT font;
    HFONT listFont; /* monospace */
    HBRUSH listBrush;
    HICON icon;

    HWND newGameButton, undoButton, flipButton, onlineButton;
    HWND resignButton, rematchButton, leaveButton;
    HWND moveList;

    Game game;
    BoardView boardView;
    SidePanel sidePanel;

    OnlineState state;
    OnlineSettings settings;
    Connection* connection; /* nullptr = offline */
    Color myColor;
    std::string opponentName;
    std::string resultTitle;
    std::string resultSubtitle;
    bool rematchRequested;
    bool opponentWantsRematch;
    bool opponentLeft;
};
