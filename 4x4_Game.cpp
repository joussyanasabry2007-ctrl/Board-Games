#include "4x4_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool  FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    auto Win = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        return board[r1][c1] == s && board[r2][c2] == s && board[r3][c3] == s;
};
    for(int i=0;i<4;i++){
        if(Win(i,0,i,1,i,2)|| Win(i,1,i,2,i,3)){return true;}
        if(Win(0,i,1,i,2,i)||Win(1,i,2,i,3,i)){return true;}
    }

return Win(0 ,0,1,1,2,2)||Win(1,0,2,1,3,2)||Win(0,3,1,2,2,1)||Win(1,2,2,1,3,0)||
       Win(1,1,2,2,3,3)||Win(0,1,1,2,2,3)|| Win(0,2,1,1,2,0)||Win(1,3,2,2,3,1);
 
}

bool  FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 16 && !is_win(player);
}
std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>>FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(16 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
 FourByFourMinimaxPlayer:: FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char  FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}


static const int MAX_DEPTH=4;

int  FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,int alpha,int beta, bool is_maximizing,
            const bgf::Player<char>& self_probe,
            const bgf::Player<char>& opp_probe) const {

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (sim_board.is_draw(self_probe)) return 0;
    if(depth>=MAX_DEPTH) return 0;

    if (is_maximizing) {
        int best = -1000;
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best=  std::max(best, minimax(sim_board, depth + 1,alpha ,beta,false,self_probe,opp_probe));
            sim_board.undo_move(move);
            alpha = std:: max(best,alpha);
            if(beta<=alpha) break;
        }
        return best;
    }
    else {
        int best =1000;
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1,alpha,beta, true,self_probe,opp_probe));
            sim_board.undo_move(move);
            beta = std:: min(best,beta);
            if(beta<=alpha) break;
        }
        return best;
    }
}
 
std::optional<bgf::Move<char>>  FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int best_score = -1000;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1,-1000,1000, false,self_probe,opp_probe);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 3): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 3 || y < 0 || y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}