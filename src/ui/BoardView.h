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

#include <windows.h>
#include <gdiplus.h>

#include <vector>

/* board drawing + mouse */
class BoardView {
public:
    /* pixels */
    static const int LEFT = 20;
    static const int TOP = 20;
    static const int SQUARE = 72;
    static const int SIZE = 8 * SQUARE;

    BoardView();
    ~BoardView();

    /* piece pngs from pieces/ next to the exe */
    bool loadImages();

    void draw(Gdiplus::Graphics& graphics, const Game& game);
    void drawPiece(Gdiplus::Graphics& graphics, Color color, char letter, int x, int y, int size);
    Gdiplus::Bitmap* getImage(Color color, char letter);

    /* true when a full move was picked */
    bool mouseDown(int x, int y, const Game& game, bool canMove, Move& move);
    bool mouseUp(int x, int y, Move& move);
    /* true = redraw */
    bool mouseMove(int x, int y);
    void cancel();

    void setFlipped(bool flipped) { this->flipped = flipped; }
    bool isFlipped() const { return flipped; }

private:
    bool squareAt(int x, int y, int& row, int& col) const;
    void squarePosition(int row, int col, int& x, int& y) const;

    void select(const Game& game, int row, int col);
    bool moveSelectedPieceTo(int row, int col, Move& move);
    int promotionChoiceAt(int x, int y) const;

    void drawSquares(Gdiplus::Graphics& graphics, const Game& game);
    void drawPieces(Gdiplus::Graphics& graphics, const Game& game);
    void drawMoveHints(Gdiplus::Graphics& graphics, const Game& game);
    void drawPromotionChoice(Gdiplus::Graphics& graphics);

    Gdiplus::Bitmap* images[2][6]; /* [color][index in KQRBNP] */
    bool flipped; /* black at the bottom */

    int selectedRow; /* -1 = none */
    int selectedCol;
    std::vector<Move> targets;

    bool mouseIsDown;
    bool dragging;
    int mouseX;
    int mouseY;

    /* promotion picker */
    bool choosingPromotion;
    Move promotionMove;
};
