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
#include "ui/BoardView.h"

#include <string>

/* right side: players, captures, status */
class SidePanel {
public:
    static const int LEFT = BoardView::LEFT + BoardView::SIZE + 20;
    static const int TOP = BoardView::TOP;
    static const int WIDTH = 264;
    static const int PLAYER_HEIGHT = 56;
    static const int STATUS_TOP = TOP + PLAYER_HEIGHT + 10;
    static const int STATUS_HEIGHT = 64;

    void draw(Gdiplus::Graphics& graphics, const Game& game, BoardView& boardView, const std::string& whiteName,
              const std::string& blackName, const std::string& title, const std::string& subtitle);

private:
    void drawPlayer(Gdiplus::Graphics& graphics, int top, Color player, const std::string& name, const Game& game,
                    BoardView& boardView);
};
