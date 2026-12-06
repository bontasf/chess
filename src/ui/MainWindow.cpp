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

#include "ui/MainWindow.h"

#include <windowsx.h>

#include <cctype>
#include <cstdio>

static const int WINDOW_WIDTH = SidePanel::LEFT + SidePanel::WIDTH + 20;
static const int WINDOW_HEIGHT = BoardView::TOP + BoardView::SIZE + 20;

/* 2 rows of buttons above the bottom player box */
static const int BUTTON_HEIGHT = 32;
static const int BUTTON_ROW_2 = BoardView::TOP + BoardView::SIZE - SidePanel::PLAYER_HEIGHT - 10 - BUTTON_HEIGHT;
static const int BUTTON_ROW_1 = BUTTON_ROW_2 - 8 - BUTTON_HEIGHT;
static const int SMALL_BUTTON_WIDTH = (SidePanel::WIDTH - 2 * 8) / 3;

/* move list between status and buttons */
static const int MOVE_LIST_TOP = SidePanel::STATUS_TOP + SidePanel::STATUS_HEIGHT + 10;
static const int MOVE_LIST_HEIGHT = BUTTON_ROW_1 - 10 - MOVE_LIST_TOP;

enum {
    ID_NEW_GAME = 101,
    ID_UNDO,
    ID_FLIP,
    ID_ONLINE,
    ID_RESIGN,
    ID_REMATCH,
    ID_LEAVE
};

/* socket events */
static const UINT WM_SOCKET = WM_APP + 1;

MainWindow* MainWindow::instance = nullptr;

MainWindow::MainWindow(HINSTANCE appInstance)
    : appInstance(appInstance), window(nullptr), shortcuts(nullptr), font(nullptr), listFont(nullptr),
      listBrush(nullptr), icon(nullptr), state(OFFLINE), connection(nullptr), myColor(WHITE),
      rematchRequested(false), opponentWantsRematch(false), opponentLeft(false)
{
    instance = this;
    settings.server = "localhost";
    settings.port = DEFAULT_PORT;
    settings.name = "Player";
}

MainWindow::~MainWindow()
{
    delete connection;
    DestroyAcceleratorTable(shortcuts);
    DeleteObject(font);
    DeleteObject(listFont);
    DeleteObject(listBrush);
    DestroyIcon(icon);
}

bool MainWindow::create()
{
    if (!boardView.loadImages()) {
        MessageBoxA(nullptr, "Could not load the piece pictures\n(the \"pieces\" folder next to chess.exe).", "Chess",
                    MB_ICONERROR);
        return false;
    }
    boardView.getImage(WHITE, 'N')->GetHICON(&icon); /* white knight as icon */

    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = appInstance;
    windowClass.lpszClassName = "ChessWindow";
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hIcon = icon;
    RegisterClassA(&windowClass);

    /* fixed size */
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT size = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
    AdjustWindowRect(&size, style, FALSE); /* + title bar and borders */
    CreateWindowA("ChessWindow", "Chess", style, CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left,
                  size.bottom - size.top, nullptr, nullptr, appInstance, nullptr);
    if (window == nullptr) {
        return false;
    }

    createControls();

    /* ctrl+N, ctrl+Z, ctrl+F */
    ACCEL keys[3] = {
        {FCONTROL | FVIRTKEY, 'N', ID_NEW_GAME},
        {FCONTROL | FVIRTKEY, 'Z', ID_UNDO},
        {FCONTROL | FVIRTKEY, 'F', ID_FLIP},
    };
    shortcuts = CreateAcceleratorTableA(keys, 3);

    refresh();
    ShowWindow(window, SW_SHOW);
    return true;
}

static HWND makeButton(HWND parent, const char* text, int id, int x, int y, int width, HFONT font)
{
    HWND button = CreateWindowA("BUTTON", text, WS_CHILD | BS_PUSHBUTTON, x, y, width, BUTTON_HEIGHT, parent,
                                (HMENU)(INT_PTR)id, nullptr, nullptr);
    SendMessageA(button, WM_SETFONT, (WPARAM)font, TRUE);
    return button;
}

void MainWindow::createControls()
{
    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    listFont = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");
    listBrush = CreateSolidBrush(RGB(38, 36, 33));

    int x1 = SidePanel::LEFT;
    int x2 = x1 + SMALL_BUTTON_WIDTH + 8;
    int x3 = x2 + SMALL_BUTTON_WIDTH + 8;

    /* some buttons share a spot, updateButtons picks */
    newGameButton = makeButton(window, "New game", ID_NEW_GAME, x1, BUTTON_ROW_1, SMALL_BUTTON_WIDTH, font);
    resignButton = makeButton(window, "Resign", ID_RESIGN, x1, BUTTON_ROW_1, SMALL_BUTTON_WIDTH, font);
    rematchButton = makeButton(window, "Rematch", ID_REMATCH, x1, BUTTON_ROW_1, SMALL_BUTTON_WIDTH, font);
    flipButton = makeButton(window, "Flip board", ID_FLIP, x2, BUTTON_ROW_1, SMALL_BUTTON_WIDTH, font);
    undoButton = makeButton(window, "Undo", ID_UNDO, x3, BUTTON_ROW_1, SMALL_BUTTON_WIDTH, font);
    onlineButton = makeButton(window, "Play online", ID_ONLINE, x1, BUTTON_ROW_2, SidePanel::WIDTH, font);
    leaveButton = makeButton(window, "Leave server", ID_LEAVE, x1, BUTTON_ROW_2, SidePanel::WIDTH, font);

    moveList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOSEL,
                             x1, MOVE_LIST_TOP, SidePanel::WIDTH, MOVE_LIST_HEIGHT, window, nullptr, nullptr, nullptr);
    SendMessageA(moveList, WM_SETFONT, (WPARAM)listFont, TRUE);
}

int MainWindow::run()
{
    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        if (!TranslateAcceleratorA(window, shortcuts, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    return (int)message.wParam;
}

LRESULT CALLBACK MainWindow::windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    /* first msgs come before CreateWindow returns */
    if (instance->window == nullptr) {
        instance->window = window;
    }
    return instance->handleMessage(message, wParam, lParam);
}

LRESULT MainWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    int x = GET_X_LPARAM(lParam);
    int y = GET_Y_LPARAM(lParam);
    Move move;

    switch (message) {
    case WM_PAINT:
        onPaint();
        return 0;

    case WM_ERASEBKGND:
        return 1; /* onPaint draws everything */

    case WM_LBUTTONDOWN:
        SetCapture(window); /* keep getting mouse msgs while dragging outside */
        if (boardView.mouseDown(x, y, game, canMoveNow(), move)) {
            playMove(move);
        }
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_MOUSEMOVE:
        if (boardView.mouseMove(x, y)) {
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONUP:
        ReleaseCapture();
        if (boardView.mouseUp(x, y, move)) {
            playMove(move);
        }
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_RBUTTONDOWN: /* cancel */
        boardView.cancel();
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_COMMAND:
        onCommand(LOWORD(wParam));
        return 0;

    case WM_SOCKET:
        onSocketEvent(lParam);
        return 0;

    case WM_CTLCOLORLISTBOX: /* move list colors */
        SetTextColor((HDC)wParam, RGB(232, 230, 227));
        SetBkColor((HDC)wParam, RGB(38, 36, 33));
        return (LRESULT)listBrush;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

void MainWindow::onPaint()
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);

    /* draw to a bitmap first, no flicker */
    Gdiplus::Bitmap buffer(WINDOW_WIDTH, WINDOW_HEIGHT);
    Gdiplus::Graphics graphics(&buffer);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.Clear(Gdiplus::Color(255, 22, 21, 18));

    boardView.draw(graphics, game);

    std::string whiteName = "White";
    std::string blackName = "Black";
    if (state == PLAYING || state == FINISHED) {
        std::string me = settings.name + " (you)";
        whiteName = (myColor == WHITE) ? me : opponentName;
        blackName = (myColor == BLACK) ? me : opponentName;
    }
    std::string title, subtitle;
    getStatusText(title, subtitle);
    sidePanel.draw(graphics, game, boardView, whiteName, blackName, title, subtitle);

    Gdiplus::Graphics screen(dc);
    screen.DrawImage(&buffer, 0, 0);
    EndPaint(window, &paint);
}

void MainWindow::onCommand(int id)
{
    switch (id) {
    case ID_NEW_GAME:
        if (state == FINISHED) {
            onCommand(ID_REMATCH); /* ctrl+N = rematch after online game */
        } else if (state == OFFLINE) {
            bool gameRunning = !game.getHistory().empty() && !game.isOver();
            if (!gameRunning || MessageBoxA(window, "Abandon the current game and start a new one?", "New game",
                                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
                game.newGame();
                boardView.cancel();
            }
        }
        break;

    case ID_UNDO:
        if (state == OFFLINE) { /* no undo online */
            game.undo();
            boardView.cancel();
        }
        break;

    case ID_FLIP:
        boardView.setFlipped(!boardView.isFlipped());
        break;

    case ID_ONLINE: {
        OnlineSettings newSettings = settings;
        if (showOnlineDialog(appInstance, window, newSettings)) {
            connectToServer(newSettings);
        }
        break;
    }

    case ID_RESIGN:
        if (state == PLAYING && !game.isOver() &&
            MessageBoxA(window, "Do you really want to resign?", "Resign", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            connection->sendLine("RESIGN");
        }
        break;

    case ID_REMATCH:
        if (state == FINISHED && !rematchRequested && !opponentLeft) {
            rematchRequested = true;
            connection->sendLine("REMATCH");
        }
        break;

    case ID_LEAVE:
        if (state != PLAYING || game.isOver() ||
            MessageBoxA(window, "Leave the server? You will lose the current game.", "Leave",
                        MB_YESNO | MB_ICONQUESTION) == IDYES) {
            leaveServer("");
        }
        break;
    }
    refresh();
}

void MainWindow::playMove(const Move& move)
{
    if (!game.makeMove(move)) {
        return;
    }
    if (state == PLAYING) {
        connection->sendLine("MOVE " + moveToText(move));
    }
    refresh();
}

bool MainWindow::canMoveNow() const
{
    if (game.isOver()) {
        return false;
    }
    if (state == OFFLINE) {
        return true;
    }
    if (state == PLAYING) {
        return game.getTurn() == myColor; /* our turn only */
    }
    return false;
}

void MainWindow::getStatusText(std::string& title, std::string& subtitle) const
{
    std::string turn = (game.getTurn() == WHITE) ? "White" : "Black";
    std::string winner = (game.getWinner() == WHITE) ? "White" : "Black";
    std::string loser = (game.getWinner() == WHITE) ? "Black" : "White";
    const std::vector<MoveRecord>& history = game.getHistory();

    switch (game.getStatus()) {
    case IN_PROGRESS:
        title = turn + " to move";
        if (game.isInCheck()) {
            subtitle = "Check!";
        } else if (history.empty()) {
            subtitle = "Drag or click a piece to move it";
        } else {
            subtitle = "Last move: " + history.back().text;
        }
        break;
    case CHECKMATE:
        title = "Checkmate";
        subtitle = winner + " wins";
        break;
    case STALEMATE:
        title = "Draw";
        subtitle = "Stalemate";
        break;
    case RESIGNED:
        title = loser + " resigned";
        subtitle = winner + " wins";
        break;
    }

    /* online texts */
    if (state == WAITING) {
        title = "Waiting for an opponent";
        subtitle = "Connected to " + settings.server + ":" + std::to_string(settings.port);
    } else if (state == PLAYING && !game.isOver()) {
        title = (game.getTurn() == myColor) ? "Your move" : "Opponent's move";
        if (history.empty()) {
            subtitle = "Playing against " + opponentName;
        }
    } else if (state == FINISHED) {
        title = resultTitle;
        subtitle = resultSubtitle;
        if (opponentLeft) {
            subtitle = "Waiting for a new opponent...";
        } else if (opponentWantsRematch) {
            subtitle = opponentName + " wants a rematch";
        }
    }
}

void MainWindow::connectToServer(const OnlineSettings& newSettings)
{
    leaveServer("");
    settings = newSettings;

    std::string error;
    connection = Connection::connectTo(settings.server, settings.port, error);
    if (connection == nullptr) {
        MessageBoxA(window, error.c_str(), "Play online", MB_ICONWARNING);
        refresh();
        return;
    }

    /* get WM_SOCKET instead of blocking */
    WSAAsyncSelect(connection->getSocket(), window, WM_SOCKET, FD_READ | FD_CLOSE);
    connection->sendLine("HELLO " + settings.name);
    state = WAITING;
    boardView.cancel();
    refresh();
}

void MainWindow::leaveServer(const std::string& notice)
{
    bool wasOnline = (state != OFFLINE);
    delete connection;
    connection = nullptr;
    state = OFFLINE;
    boardView.cancel();
    refresh();

    if (wasOnline && !notice.empty()) {
        MessageBoxA(window, notice.c_str(), "Play online", MB_ICONINFORMATION);
    }
}

void MainWindow::onSocketEvent(LPARAM lParam)
{
    if (connection == nullptr) {
        return; /* late msg after leaving */
    }

    bool stillOpen = connection->receive();
    std::string line;
    /* connection can die in here */
    while (connection != nullptr && connection->nextLine(line)) {
        onServerMessage(line);
    }

    if (connection != nullptr && (!stillOpen || WSAGETSELECTEVENT(lParam) == FD_CLOSE)) {
        leaveServer("The connection to the server was closed.");
    }
    refresh();
}

/* protocol is in README */
void MainWindow::onServerMessage(const std::string& line)
{
    std::string command, argument;
    splitFirstWord(line, command, argument);

    if (command == "WELCOME") {
        state = WAITING;
    } else if (command == "START") {
        std::string colorText;
        splitFirstWord(argument, colorText, opponentName);
        myColor = (colorText == "white") ? WHITE : BLACK;
        game.newGame();
        boardView.cancel();
        boardView.setFlipped(myColor == BLACK); /* our side at the bottom */
        state = PLAYING;
        rematchRequested = false;
        opponentWantsRematch = false;
        opponentLeft = false;
        FlashWindow(window, TRUE);
    } else if (command == "MOVE") {
        /* server already checked it */
        Move move;
        if (state == PLAYING && game.getTurn() != myColor && textToMove(argument, move) && game.makeMove(move)) {
            boardView.cancel();
            FlashWindow(window, TRUE);
        } else {
            leaveServer("The server sent an invalid move.");
        }
    } else if (command == "REMATCH") {
        opponentWantsRematch = true;
    } else if (command == "GAMEOVER") {
        std::string winner, reason;
        splitFirstWord(argument, winner, reason);
        state = FINISHED;
        rematchRequested = false;
        opponentWantsRematch = false;
        opponentLeft = (reason == "opponent left");
        boardView.cancel();

        if (reason == "resignation" && !game.isOver()) {
            game.resign(winner == "white" ? BLACK : WHITE); /* so the board shows it too */
        }
        std::string myColorText = (myColor == WHITE) ? "white" : "black";
        if (winner == "draw") {
            resultTitle = "Draw";
        } else if (winner == myColorText) {
            resultTitle = "You won";
        } else {
            resultTitle = "You lost";
        }
        resultSubtitle = reason;
        if (!resultSubtitle.empty()) {
            resultSubtitle[0] = (char)toupper(resultSubtitle[0]);
        }
    } else if (command == "ERROR") {
        leaveServer("The server says: " + argument);
    }
}

void MainWindow::refresh()
{
    updateMoveList();
    updateButtons();
    InvalidateRect(window, nullptr, FALSE);
}

void MainWindow::updateMoveList()
{
    /* e.g. "  1.  e2-e4      e7-e5" */
    SendMessageA(moveList, LB_RESETCONTENT, 0, 0);
    const std::vector<MoveRecord>& history = game.getHistory();
    for (size_t i = 0; i < history.size(); i += 2) {
        std::string blackMove = (i + 1 < history.size()) ? history[i + 1].text : "";
        char line[64];
        snprintf(line, sizeof(line), "%3d.  %-10s %s", (int)(i / 2 + 1), history[i].text.c_str(), blackMove.c_str());
        SendMessageA(moveList, LB_ADDSTRING, 0, (LPARAM)line);
    }
    /* scroll to bottom */
    int count = (int)SendMessageA(moveList, LB_GETCOUNT, 0, 0);
    SendMessageA(moveList, LB_SETTOPINDEX, count > 0 ? count - 1 : 0, 0);
}

static void show(HWND control, bool visible)
{
    ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
}

void MainWindow::updateButtons()
{
    bool offline = (state == OFFLINE);
    show(flipButton, true);
    show(newGameButton, offline);
    show(undoButton, offline);
    show(onlineButton, offline);
    show(leaveButton, !offline);
    show(resignButton, state == WAITING || state == PLAYING);
    show(rematchButton, state == FINISHED);

    EnableWindow(undoButton, !game.getHistory().empty());
    EnableWindow(resignButton, state == PLAYING && !game.isOver());
    EnableWindow(rematchButton, !rematchRequested && !opponentLeft);
    SetWindowTextA(rematchButton, rematchRequested ? "Asked..." : "Rematch");
}
