// QtGames.cpp : the whole GUI for all games, in one file (Qt Widgets)
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <cstdlib>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

// The unchanged framework and game files
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "FiveByFiveBoard.h"
#include "Word_board_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "4x4_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

// ================= Part 1: Connecting a game to the window =================

// Non-template interface: the window can hold any game through this pointer.
class IGameSession {
public:
    virtual ~IGameSession() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual std::string cell(int r, int c) const = 0;
    virtual bool usable(int r, int c) const { return true; }   // false = no button here
    virtual std::vector<std::string> choices() const { return {}; }  // Word and Numerical
    virtual bool click(int r, int c, const std::string& choice) = 0;  // human move
    virtual bool isSelected(int r, int c) const { return false; }  // 4x4 highlight
    virtual bool step_ai() = 0;                                // computer move
    virtual bool over() const = 0;
    virtual bool human_turn() const = 0;
    virtual std::string status() const = 0;
};

// Generic session: wraps the unchanged framework GameEngine<T>.
template <typename T>
class GameSession : public IGameSession {
protected:
    std::shared_ptr<bgf::Board<T>> board;
    bgf::GameEngine<T> engine;

    // Symbol placed by a human move (Word and Numerical override it)
    virtual T move_symbol(const std::string&) const { return engine.get_current_player().get_symbol(); }

public:
    using Players = std::array<std::shared_ptr<bgf::Player<T>>, 2>;

    GameSession(std::shared_ptr<bgf::Board<T>> b, Players p)
        : board(b), engine(b, p, nullptr) {}

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }

    std::string cell(int r, int c) const override {
        // When the game ends, show the real board (reveals Memory marks)
        T value = over() ? board->get_board_matrix()[r][c] : board->get_display_matrix()[r][c];
        if constexpr (std::is_same_v<T, char>) return std::string(1, value);
        else return value == 0 ? std::string() : std::to_string(value);
    }

    bool click(int r, int c, const std::string& choice) override {
        if (over() || !human_turn()) return false;
        return engine.submit_move(bgf::Move<T>(r, c, move_symbol(choice)));
    }

    bool step_ai() override { return engine.step_ai(); }
    bool over() const override { return engine.get_status() != bgf::GameStatus::IN_PROGRESS; }
    bool human_turn() const override {
        return engine.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    std::string status() const override {
        if (over()) return engine.get_status_message();
        return "Turn: " + engine.get_current_player().get_name();
    }
};

// 4x4 moves pieces: first click picks a piece, second click picks where it goes
class FourByFourSession : public GameSession<char> {
private:
    int fromR = -1, fromC = -1;              // -1 means nothing is selected
public:
    using GameSession<char>::GameSession;

    bool isSelected(int r, int c) const override { return r == fromR && c == fromC; }

    bool click(int r, int c, const std::string&) override {
        if (over() || !human_turn()) return false;
        char mine = engine.get_current_player().get_symbol();
        if (board->get_cell(r, c) == mine) {             // select (or change) the piece
            fromR = r;
            fromC = c;
            return true;
        }
        if (fromR < 0) return false;
        if (!engine.submit_move(bgf::Move<char>(r, c, mine, fromR, fromC))) return false;
        fromR = fromC = -1;
        return true;
    }
};

class PyramidSession : public GameSession<char> {
public:
    using GameSession<char>::GameSession;
    bool usable(int r, int c) const override { return c >= 2 - r && c <= 2 + r; }
};

class DiamondSession : public GameSession<char> {
public:
    using GameSession<char>::GameSession;
    bool usable(int r, int c) const override { return std::abs(r - 3) + std::abs(c - 3) <= 3; }
};

class SUSSession : public GameSession<char> {
private:
    std::shared_ptr<SUSBoard> sus;
public:
    SUSSession(std::shared_ptr<SUSBoard> b, Players p) : GameSession<char>(b, p), sus(b) {}
    std::string status() const override {
        return GameSession<char>::status() + "   |   S: " + std::to_string(sus->get_score('S'))
            + "   U: " + std::to_string(sus->get_score('U'));
    }
};

class NumericalSession : public GameSession<int> {
protected:
    int move_symbol(const std::string& choice) const override { return std::stoi(choice); }
public:
    using GameSession<int>::GameSession;

    // Unused numbers with the same parity (odd/even) as the current player
    std::vector<std::string> choices() const override {
        std::vector<std::string> result;
        int parity = engine.get_current_player().get_symbol() % 2;
        for (int n = 1; n <= 9; ++n) {
            bool used = false;
            for (const auto& row : board->get_board_matrix())
                for (int value : row) if (value == n) used = true;
            if (!used && n % 2 == parity) result.push_back(std::to_string(n));
        }
        return result;
    }
};

class WordSession : public GameSession<char> {
protected:
    char move_symbol(const std::string& choice) const override { return choice[0]; }
public:
    using GameSession<char>::GameSession;
    std::vector<std::string> choices() const override {
        std::vector<std::string> letters;
        for (char letter = 'A'; letter <= 'Z'; ++letter) letters.push_back(std::string(1, letter));
        return letters;
    }
};

class FiveByFiveSession : public GameSession<char> {
private:
    std::shared_ptr<five_by_five_board> five;
public:
    FiveByFiveSession(std::shared_ptr<five_by_five_board> b, Players p) : GameSession<char>(b, p), five(b) {}
    std::string status() const override {
        return GameSession<char>::status() + "   |   X: " + std::to_string(five->count_lines('X'))
            + "   O: " + std::to_string(five->count_lines('O'));
    }
};

// ================= Part 2: Creating players and games =================

// AI = the game's smart player class, or void if the game has none
template <typename T, typename AI>
std::shared_ptr<bgf::Player<T>> makePlayer(int type, const std::string& name, T symbol) {
    if (type == 1) return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    if constexpr (!std::is_void_v<AI>) {
        if (type == 2) return std::make_shared<AI>(name, symbol);
    }
    return std::make_shared<bgf::Player<T>>(name, symbol, bgf::PlayerType::HUMAN);
}

template <typename Session, typename BoardT, typename T, typename AI>
std::unique_ptr<IGameSession> makeGame(const std::string* n, const int* t, T s1, T s2) {
    typename GameSession<T>::Players players = {
        makePlayer<T, AI>(t[0], n[0], s1), makePlayer<T, AI>(t[1], n[1], s2) };
    return std::make_unique<Session>(std::make_shared<BoardT>(), players);
}

struct GameInfo {
    const char* emoji;      // little icon shown next to the game name
    const char* title;
    const char* tip;        // how-to-play text shown as a tooltip (HTML allowed)
    bool hasAI;
    std::unique_ptr<IGameSession>(*make)(const std::string*, const int*);
};

#define GAME(emoji, title, tip, hasAI, Session, Board, T, AI, s1, s2) \
    { emoji, title, tip, hasAI, [](const std::string* n, const int* t) { \
        return makeGame<Session, Board, T, AI>(n, t, s1, s2); } }

const GameInfo GAMES[] = {
    GAME("\u274C\u2B55", "X-O",
        "The classic! Take turns placing X and O on a 3x3 grid.<br>"
        "The first player to get <b>3 in a row</b> (across, down or diagonal) wins.<br>"
        "If the board fills up with no line, it's a draw.",
        true, GameSession<char>, XOBoard, char, XOMinimaxPlayer, 'X', 'O'),
    GAME("\U0001F6F8", "SUS",
        "One player places <b>S</b>, the other places <b>U</b> on a 3x3 grid.<br>"
        "Every time you complete the sequence <b>S-U-S</b> you score a point.<br>"
        "When the board is full, the player with the most points wins.",
        true, SUSSession, SUSBoard, char, SUSMinimaxPlayer, 'S', 'U'),
    GAME("\U0001F534", "Four in a Row",
        "Connect <b>4</b> of your marks in a row: across, down or diagonally.<br>"
        "Pieces fall to the lowest free spot of the column you choose.<br>"
        "Block your opponent while building your own line!",
        true, GameSession<char>, FourInARowBoard, char, FourInARowMinimaxPlayer, 'X', 'O'),
    GAME("\U0001F3AF", "5x5 Tic-Tac-Toe",
        "Play on a 5x5 board until the board is almost full (24 moves).<br>"
        "Then count the <b>lines of 3</b> each player made.<br>"
        "The player with the most lines wins.",
        true, FiveByFiveSession, five_by_five_board, char, five_by_five_smartAI, 'X', 'O'),
    GAME("\U0001F524", "Word Tic-Tac-Toe",
        "Pick <b>any letter</b> from the box above the board, then click a square.<br>"
        "Both players may use any letter.<br>"
        "Make a valid <b>3-letter word</b> in a row, column or diagonal to win!",
        true, WordSession, WordBoard, char, WordMinimaxPlayer, '\0', '\0'),
    GAME("\U0001F480", "Misere Tic-Tac-Toe",
        "Tic-tac-toe in reverse!<br>"
        "If you make <b>3 in a row</b>, you <b>lose</b>.<br>"
        "Force your opponent to complete a line first.",
        true, GameSession<char>, MisereBoard, char, MisereMinMaxPlayer, 'X', 'O'),
    GAME("\U0001F48E", "Diamond Tic-Tac-Toe",
        "Play on a diamond-shaped board.<br>"
        "Win by building a line of <b>3</b> and a line of <b>4</b> of your own marks<br>"
        "(in different directions).",
        true, DiamondSession, DiamondBoard, char, DiamondMinimaxPlayer, 'X', 'O'),
    GAME("\u265F\uFE0F", "4x4 Tic-Tac-Toe",
        "Each player has pieces on the 4x4 board.<br>"
        "On your turn <b>click one of your pieces</b>, then click an <b>empty square next to it</b> to move it.<br>"
        "Line up <b>3 pieces</b> in a row to win.",
        true, FourByFourSession, FourByFourBoard, char, FourByFourMinimaxPlayer, 'X', 'O'),
    GAME("\U0001F53A", "Pyramid Tic-Tac-Toe",
        "Play on a pyramid-shaped board: 1 square on top, 3 in the middle, 5 at the bottom.<br>"
        "Get <b>3 in a row</b> (across, down or diagonal) to win.",
        true, PyramidSession, PyramidBoard, char, PyramidMinimaxPlayer, 'X', 'O'),
    GAME("\U0001F522", "Numerical Tic-Tac-Toe",
        "Player 1 plays the <b>odd</b> numbers (1,3,5,7,9), Player 2 the <b>even</b> ones (2,4,6,8).<br>"
        "Choose a number in the box above the board; each number can be used once.<br>"
        "First to make a row, column or diagonal that <b>adds up to 15</b> wins.",
        false, NumericalSession, NumericalBoard, int, void, 1, 2),
    GAME("\u267E\uFE0F", "Infinity Tic-Tac-Toe",
        "Like X-O, but the game never fills up: <b>old marks disappear</b> as you keep playing.<br>"
        "Make <b>3 in a row</b> before your earliest marks vanish!",
        false, GameSession<char>, InfinityBoard, char, void, 'X', 'O'),
    GAME("\U0001F9E0", "Memory Tic-Tac-Toe",
        "Marks are <b>hidden</b> as soon as they are placed, so remember where everyone played!<br>"
        "Make <b>3 in a row</b> to win. Everything is revealed when the game ends.",
        false, GameSession<char>, MemoryBoard, char, void, 'X', 'O'),
};

// ================= Part 3: The Qt window =================

// Tooltip text for a game: bold "emoji + name" followed by its rules
QString gameTip(const GameInfo& g) {
    return QString("<b>%1  %2</b><br>%3").arg(QString::fromUtf8(g.emoji), QString::fromUtf8(g.title), QString::fromUtf8(g.tip));
}

class MainWindow : public QMainWindow {
private:
    std::unique_ptr<IGameSession> game;
    int selected = 0;
    std::string names[2] = { "Player 1", "Player 2" };
    int types[2] = { 0, 0 };                 // 0 human, 1 random, 2 smart AI

    // widgets of the game screen
    QLabel* status = nullptr;
    QComboBox* choices = nullptr;
    QPushButton* cells[9][9] = {};

    // Creates a button and says what happens when it is clicked
    template <typename Action>
    QPushButton* makeButton(const QString& text, Action action) {
        QPushButton* button = new QPushButton(text);
        connect(button, &QPushButton::clicked, this, action);
        return button;
    }

    void showMenu() {
        QWidget* page = new QWidget;
        QGridLayout* grid = new QGridLayout(page);
        QLabel* title = new QLabel(QString::fromUtf8("\U0001F3AE  BOARD GAMES  \U0001F579\uFE0F"));
        title->setObjectName("title");
        title->setAlignment(Qt::AlignCenter);
        grid->addWidget(title, 0, 0, 1, 2);      // spans both columns
        grid->setAlignment(Qt::AlignCenter);     // keep the menu in the middle
        grid->setSpacing(14);
        int i = 0;
        for (const GameInfo& info : GAMES) {
            QPushButton* button = makeButton(QString::fromUtf8(info.emoji) + "  " + QString::fromUtf8(info.title),
                                             [this, i] { selected = i; showSetup(); });
            button->setToolTip(gameTip(info));    // hover to read how the game works
            // neon borders in turn: cyan, pink, green, purple
            const char* neon[] = { "#3DF5FF", "#FF5FA2", "#6DFFB0", "#B78BFF" };
            button->setStyleSheet(QString("border: 3px solid %1; font-size: 21px;").arg(neon[i % 4]));
            button->setMinimumSize(290, 66);      // bigger menu items
            grid->addWidget(button, i / 2 + 1, i % 2);   // row 0 is the title
            ++i;
        }
        setCentralWidget(page);              // Qt deletes the previous screen
    }

    void showSetup() {
        QWidget* page = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(page);
        QLabel* gameName = new QLabel(QString::fromUtf8(GAMES[selected].emoji) + "  " + QString::fromUtf8(GAMES[selected].title));
        gameName->setToolTip(gameTip(GAMES[selected]));
        layout->addWidget(gameName);

        QLineEdit* edit[2];
        QComboBox* combo[2];
        for (int p = 0; p < 2; ++p) {
            layout->addWidget(new QLabel(QString("Player %1 name and type:").arg(p + 1)));
            edit[p] = new QLineEdit(QString::fromStdString(names[p]));
            combo[p] = new QComboBox;
            combo[p]->addItem(QString::fromUtf8("\U0001F464  Human"));
            combo[p]->addItem(QString::fromUtf8("\U0001F3B2  Random Computer"));
            combo[p]->setItemData(0, "A real person who clicks the squares", Qt::ToolTipRole);
            combo[p]->setItemData(1, "The computer plays any legal move (easy)", Qt::ToolTipRole);
            if (GAMES[selected].hasAI) {
                combo[p]->addItem(QString::fromUtf8("\U0001F916  Smart AI"));
                combo[p]->setItemData(2, "The computer looks ahead and plays the best move (hard!)", Qt::ToolTipRole);
            }
            edit[p]->setToolTip("Type the player's name");
            layout->addWidget(edit[p]);
            layout->addWidget(combo[p]);
        }

        QLineEdit* e0 = edit[0]; QLineEdit* e1 = edit[1];
        QComboBox* c0 = combo[0]; QComboBox* c1 = combo[1];
        QPushButton* start = makeButton(QString::fromUtf8("\u25B6\uFE0F  Start"), [this, e0, e1, c0, c1] {
            names[0] = e0->text().toStdString();
            names[1] = e1->text().toStdString();
            types[0] = c0->currentIndex();
            types[1] = c1->currentIndex();
            startGame();
        });
        start->setObjectName("action");
        start->setToolTip("Start the game");
        layout->addWidget(start);
        QPushButton* back = makeButton(QString::fromUtf8("\u2B05\uFE0F  Back"), [this] { showMenu(); });
        back->setToolTip("Return to the game list");
        layout->addWidget(back);
        setCentralWidget(page);
    }

    void startGame() {
        game = GAMES[selected].make(names, types);

        QWidget* page = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(page);
        status = new QLabel;
        status->setAlignment(Qt::AlignCenter);
        status->setToolTip(gameTip(GAMES[selected]));   // rules are always one hover away
        layout->addWidget(status);

        choices = nullptr;
        if (!game->choices().empty()) {      // Word and Numerical
            choices = new QComboBox;
            choices->setToolTip(QString(GAMES[selected].title).startsWith("Word")
                ? "Pick the letter you want to place, then click a square"
                : "Pick the number you want to place, then click a square");
            layout->addWidget(choices);
        }

        QGridLayout* grid = new QGridLayout;
        for (int r = 0; r < game->rows(); ++r) {
            for (int c = 0; c < game->cols(); ++c) {
                cells[r][c] = nullptr;
                if (!game->usable(r, c)) continue;
                cells[r][c] = makeButton("", [this, r, c] {
                    std::string choice = choices ? choices->currentText().toStdString() : "";
                    if (game->click(r, c, choice)) refresh();
                });
                cells[r][c]->setObjectName("cell");
                cells[r][c]->setFixedSize(68, 68);
                grid->addWidget(cells[r][c], r, c);
            }
        }
        layout->addLayout(grid);
        QPushButton* restart = makeButton(QString::fromUtf8("\U0001F504  Restart"), [this] { startGame(); });
        restart->setObjectName("action");
        restart->setToolTip("Start a new round with the same players");
        layout->addWidget(restart);
        QPushButton* menu = makeButton(QString::fromUtf8("\U0001F3E0  Main Menu"), [this] { showMenu(); });
        menu->setToolTip("Go back to the list of games");
        layout->addWidget(menu);
        setCentralWidget(page);
        refresh();
    }

    // Copy the board to the buttons, then let the computer move if it is its turn
    void refresh() {
        for (int r = 0; r < game->rows(); ++r)
            for (int c = 0; c < game->cols(); ++c)
                if (cells[r][c]) {
                    QString mark = QString::fromStdString(game->cell(r, c));
                    QString color = "#FFFFFF";
                    // Word letters belong to nobody, so they stay white
                    if (!QString(GAMES[selected].title).startsWith("Word")) {
                        if (QString("XS13579").contains(mark)) color = "#FF5A5F";
                        if (QString("OU2468").contains(mark)) color = "#3DF5FF";
                    }
                    cells[r][c]->setText(mark);
                    QString style = "color: " + color + ";";
                    if (game->isSelected(r, c)) style += " background: #6A4FE0; border-color: #FFE600;";
                    cells[r][c]->setStyleSheet(style);
                }

        status->setText(QString::fromStdString(game->status()));

        if (choices) {
            choices->clear();
            for (const std::string& item : game->choices())
                choices->addItem(QString::fromStdString(item));
        }

        if (game->over()) {
            QMessageBox::information(this, QString::fromUtf8("\U0001F3C6 Game Over"), QString::fromStdString(game->status()));
        }
        else if (!game->human_turn()) {
            // "status" is the context: if the screen is closed, the timer is cancelled
            QTimer::singleShot(500, status, [this] { if (game->step_ai()) refresh(); });
        }
    }

public:
    MainWindow() {
        setWindowTitle("Board Games");
        resize(620, 760);
        showMenu();
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QDir::setCurrent(QCoreApplication::applicationDirPath());   // so Word finds dic.txt

    // Candy arcade colors (style sheets work like CSS)
    app.setStyleSheet(
        "QMainWindow { background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #07042B, stop:0.6 #140A52, stop:0.85 #4B2A99, stop:1 #B7689C); }"
        "QMessageBox { background: #140A52; }"
        "QToolTip { background: #140A52; color: white; border: 2px solid #3DF5FF; padding: 6px; font-size: 14px; }"
        "QLabel { color: #FF6B6B; font-family: 'Menlo'; font-size: 19px; font-weight: bold; }"
        "QLabel#title { color: #FF4B45; font-size: 40px; padding: 10px; }"
        "QPushButton { background: #1B1266; color: white; font-family: 'Menlo'; font-size: 15px; font-weight: bold; padding: 11px; border: 2px solid #3DF5FF; border-radius: 10px; }"
        "QPushButton#action { background: #E8434A; border: 2px solid #FF8A8A; }"
        "QPushButton#cell { background: #1B1266; font-size: 32px; padding: 0; border: 3px solid #3DF5FF; }"
        "QPushButton:pressed, QPushButton#cell:pressed { background: #5B3FD6; }"
        "QLineEdit, QComboBox { background: #1B1266; color: white; font-size: 16px; padding: 4px; border: 2px solid #B78BFF; }");

    MainWindow window;
    window.show();
    return app.exec();
}
