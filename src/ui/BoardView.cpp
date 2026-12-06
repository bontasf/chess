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

#include "ui/BoardView.h"

#include <string>

/* argb */
static const Gdiplus::Color LIGHT_SQUARE(255, 255, 240, 0);
static const Gdiplus::Color DARK_SQUARE(255, 0, 80, 170);
static const Gdiplus::Color LAST_MOVE(110, 230, 10, 20);
static const Gdiplus::Color SELECTED(180, 230, 10, 20);
static const Gdiplus::Color CHECK(200, 255, 0, 0); /* check */
static const Gdiplus::Color MOVE_HINT(140, 0, 42, 92);
static const Gdiplus::Color PROMOTION_DIM(160, 0, 0, 0);
static const Gdiplus::Color PROMOTION_CIRCLE(255, 232, 230, 227);

static const char* PIECE_LETTERS = "KQRBNP";
static const char* PROMOTION_CHOICES = "QNRB";

BoardView::BoardView()
{
    for (int color = 0; color < 2; color++) {
        for (int i = 0; i < 6; i++) {
            images[color][i] = nullptr;
        }
    }
    flipped = false;
    cancel();
}

BoardView::~BoardView()
{
    for (int color = 0; color < 2; color++) {
        for (int i = 0; i < 6; i++) {
            delete images[color][i];
        }
    }
}

bool BoardView::loadImages()
{
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring folder = exePath;
    folder = folder.substr(0, folder.find_last_of(L'\\') + 1) + L"pieces\\";

    for (int color = 0; color < 2; color++) {
        for (int i = 0; i < 6; i++) {
            /* e.g. wK.png */
            std::wstring file = folder + (color == WHITE ? L'w' : L'b') + (wchar_t)PIECE_LETTERS[i] + L".png";
            Gdiplus::Bitmap original(file.c_str());
            if (original.GetLastStatus() != Gdiplus::Ok) {
                return false;
            }
            /* shrink once so drawing is fast */
            images[color][i] = new Gdiplus::Bitmap(SQUARE, SQUARE, PixelFormat32bppPARGB);
            Gdiplus::Graphics graphics(images[color][i]);
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            graphics.DrawImage(&original, 0, 0, SQUARE, SQUARE);
        }
    }
    return true;
}

Gdiplus::Bitmap* BoardView::getImage(Color color, char letter)
{
    std::string letters = PIECE_LETTERS;
    return images[color][letters.find(letter)];
}

void BoardView::drawPiece(Gdiplus::Graphics& graphics, Color color, char letter, int x, int y, int size)
{
    graphics.DrawImage(getImage(color, letter), x, y, size, size);
}

bool BoardView::squareAt(int x, int y, int& row, int& col) const
{
    if (x < LEFT || y < TOP || x >= LEFT + SIZE || y >= TOP + SIZE) {
        return false;
    }
    int column = (x - LEFT) / SQUARE;
    int line = (y - TOP) / SQUARE;
    if (flipped) {
        row = line;
        col = 7 - column;
    } else {
        row = 7 - line;
        col = column;
    }
    return true;
}

void BoardView::squarePosition(int row, int col, int& x, int& y) const
{
    int column = flipped ? 7 - col : col;
    int line = flipped ? row : 7 - row;
    x = LEFT + column * SQUARE;
    y = TOP + line * SQUARE;
}

bool BoardView::mouseDown(int x, int y, const Game& game, bool canMove, Move& move)
{
    /* promotion picker open: pick a piece or click anywhere to cancel */
    if (choosingPromotion) {
        int choice = promotionChoiceAt(x, y);
        move = promotionMove;
        cancel();
        if (choice >= 0) {
            move.promotion = PROMOTION_CHOICES[choice];
            return true;
        }
        return false;
    }

    int row, col;
    if (!squareAt(x, y, row, col)) {
        cancel();
        return false;
    }

    if (moveSelectedPieceTo(row, col, move)) {
        return true;
    }
    if (choosingPromotion) {
        return false; /* wait for the promo choice */
    }

    /* own piece, select it */
    Piece* piece = game.getBoard().getPiece(row, col);
    if (canMove && piece != nullptr && piece->getColor() == game.getTurn()) {
        select(game, row, col);
        mouseIsDown = true;
        mouseX = x;
        mouseY = y;
    } else {
        cancel();
    }
    return false;
}

bool BoardView::mouseMove(int x, int y)
{
    if (!mouseIsDown) {
        return false;
    }
    dragging = true;
    mouseX = x;
    mouseY = y;
    return true;
}

bool BoardView::mouseUp(int x, int y, Move& move)
{
    bool wasDragging = dragging;
    mouseIsDown = false;
    dragging = false;

    /* dropped: move if legal, else it snaps back */
    int row, col;
    if (wasDragging && squareAt(x, y, row, col)) {
        return moveSelectedPieceTo(row, col, move);
    }
    return false;
}

void BoardView::cancel()
{
    selectedRow = -1;
    selectedCol = -1;
    targets.clear();
    mouseIsDown = false;
    dragging = false;
    choosingPromotion = false;
}

void BoardView::select(const Game& game, int row, int col)
{
    selectedRow = row;
    selectedCol = col;
    targets.clear();

    std::vector<Move> moves = game.getLegalMoves();
    for (size_t i = 0; i < moves.size(); i++) {
        Move& m = moves[i];
        /* promotions come in 4, keep one */
        if (m.fromRow == row && m.fromCol == col && (m.promotion == 0 || m.promotion == 'Q')) {
            targets.push_back(m);
        }
    }
}

bool BoardView::moveSelectedPieceTo(int row, int col, Move& move)
{
    for (size_t i = 0; i < targets.size(); i++) {
        if (targets[i].toRow == row && targets[i].toCol == col) {
            if (targets[i].promotion != 0) {
                choosingPromotion = true;
                promotionMove = targets[i];
                targets.clear();
                return false;
            }
            move = targets[i];
            cancel();
            return true;
        }
    }
    return false;
}

/* returns 0..3 or -1 */
int BoardView::promotionChoiceAt(int x, int y) const
{
    int row, col;
    if (!squareAt(x, y, row, col) || col != promotionMove.toCol) {
        return -1;
    }
    int direction = (promotionMove.toRow == 7) ? -1 : 1;
    for (int i = 0; i < 4; i++) {
        if (row == promotionMove.toRow + i * direction) {
            return i;
        }
    }
    return -1;
}

void BoardView::draw(Gdiplus::Graphics& graphics, const Game& game)
{
    drawSquares(graphics, game);
    drawPieces(graphics, game);
    drawMoveHints(graphics, game);

    /* dragged piece follows the mouse */
    if (dragging && selectedRow >= 0) {
        Piece* piece = game.getBoard().getPiece(selectedRow, selectedCol);
        drawPiece(graphics, piece->getColor(), piece->getLetter(), mouseX - SQUARE / 2, mouseY - SQUARE / 2,
                  SQUARE);
    }
    if (choosingPromotion) {
        drawPromotionChoice(graphics);
    }
}

void BoardView::drawSquares(Gdiplus::Graphics& graphics, const Game& game)
{
    int x, y;
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Gdiplus::SolidBrush brush((row + col) % 2 == 0 ? DARK_SQUARE : LIGHT_SQUARE);
            squarePosition(row, col, x, y);
            graphics.FillRectangle(&brush, x, y, SQUARE, SQUARE);
        }
    }

    /* last move */
    if (!game.getHistory().empty()) {
        const Move& last = game.getHistory().back().move;
        Gdiplus::SolidBrush brush(LAST_MOVE);
        squarePosition(last.fromRow, last.fromCol, x, y);
        graphics.FillRectangle(&brush, x, y, SQUARE, SQUARE);
        squarePosition(last.toRow, last.toCol, x, y);
        graphics.FillRectangle(&brush, x, y, SQUARE, SQUARE);
    }

    if (selectedRow >= 0) {
        Gdiplus::SolidBrush brush(SELECTED);
        squarePosition(selectedRow, selectedCol, x, y);
        graphics.FillRectangle(&brush, x, y, SQUARE, SQUARE);
    }

    /* check */
    int kingRow, kingCol;
    if (game.isInCheck() && game.getBoard().findKing(game.getTurn(), kingRow, kingCol)) {
        Gdiplus::SolidBrush brush(CHECK);
        squarePosition(kingRow, kingCol, x, y);
        graphics.FillEllipse(&brush, x, y, SQUARE, SQUARE);
    }

    /* coords */
    Gdiplus::Font font(L"Segoe UI", 12, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    for (int i = 0; i < 8; i++) {
        int row = i;
        int col = flipped ? 7 : 0;
        squarePosition(row, col, x, y);
        Gdiplus::SolidBrush rankBrush((row + col) % 2 == 0 ? LIGHT_SQUARE : DARK_SQUARE);
        wchar_t rankText[2] = {(wchar_t)(L'1' + row), 0};
        graphics.DrawString(rankText, 1, &font, Gdiplus::PointF(x + 2.0f, y + 1.0f), &rankBrush);

        row = flipped ? 7 : 0;
        col = i;
        squarePosition(row, col, x, y);
        Gdiplus::SolidBrush fileBrush((row + col) % 2 == 0 ? LIGHT_SQUARE : DARK_SQUARE);
        wchar_t fileText[2] = {(wchar_t)(L'a' + col), 0};
        graphics.DrawString(fileText, 1, &font, Gdiplus::PointF(x + SQUARE - 11.0f, y + SQUARE - 17.0f),
                            &fileBrush);
    }
}

void BoardView::drawPieces(Gdiplus::Graphics& graphics, const Game& game)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = game.getBoard().getPiece(row, col);
            bool beingDragged = dragging && row == selectedRow && col == selectedCol;
            if (piece != nullptr && !beingDragged) {
                int x, y;
                squarePosition(row, col, x, y);
                drawPiece(graphics, piece->getColor(), piece->getLetter(), x, y, SQUARE);
            }
        }
    }
}

void BoardView::drawMoveHints(Gdiplus::Graphics& graphics, const Game& game)
{
    Gdiplus::SolidBrush dotBrush(MOVE_HINT);
    Gdiplus::Pen ringPen(MOVE_HINT, 6);

    for (size_t i = 0; i < targets.size(); i++) {
        int x, y;
        squarePosition(targets[i].toRow, targets[i].toCol, x, y);
        /* diagonal pawn = capture */
        bool capture = game.getBoard().getPiece(targets[i].toRow, targets[i].toCol) != nullptr ||
                       (game.getBoard().getPiece(selectedRow, selectedCol)->getLetter() == 'P' &&
                        targets[i].toCol != selectedCol);
        if (capture) {
            graphics.DrawEllipse(&ringPen, x + 5, y + 5, SQUARE - 10, SQUARE - 10);
        } else {
            int dot = SQUARE / 3;
            graphics.FillEllipse(&dotBrush, x + (SQUARE - dot) / 2, y + (SQUARE - dot) / 2, dot, dot);
        }
    }
}

void BoardView::drawPromotionChoice(Gdiplus::Graphics& graphics)
{
    Gdiplus::SolidBrush dimBrush(PROMOTION_DIM);
    graphics.FillRectangle(&dimBrush, LEFT, TOP, SIZE, SIZE);

    Color color = (promotionMove.toRow == 7) ? WHITE : BLACK;
    int direction = (promotionMove.toRow == 7) ? -1 : 1;
    Gdiplus::SolidBrush circleBrush(PROMOTION_CIRCLE);
    for (int i = 0; i < 4; i++) {
        int x, y;
        squarePosition(promotionMove.toRow + i * direction, promotionMove.toCol, x, y);
        graphics.FillEllipse(&circleBrush, x + 2, y + 2, SQUARE - 4, SQUARE - 4);
        drawPiece(graphics, color, PROMOTION_CHOICES[i], x + 7, y + 7, SQUARE - 14);
    }
}
