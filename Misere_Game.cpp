#include "Misere_Game.h"

#include<algorithm>
#include<map>
#include<string>
#include<iostream>
#include<limits>
#include<utility>

namespace {
    bool has_three_in_arow(const std::vector<std::vector<char>>& matrix, char symbol) {
        for (int i = 0; i < 3; i++) {
            if (matrix[i][0] == symbol && matrix[i][1] == symbol && matrix[i][2] == symbol){
                return true;
            }

            if (matrix[0][i] == symbol && matrix[1][i] == symbol && matrix[2][i] == symbol){
                return true;
            }
        }

        if (matrix[0][0] == symbol && matrix[1][1] == symbol && matrix[2][2] == symbol) {
            return true;
        }

        if (matrix[0][2] == symbol && matrix[1][1] == symbol && matrix[2][0] == symbol) {
            return true;
        }

        return false;
    }
}

MisereBoard::MisereBoard() 
  :bgf::Board<char>(3, 3, BLANK){
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (symbol != 'X' && symbol != 'O')) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;

    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol() || n_moves <= 0) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;

    return true;
}

bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    (void) player;
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    return has_three_in_arow(get_board_matrix(), symbol);
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    (void) player;

    if (n_moves != 9){
        return false;
    }

    return !has_three_in_arow(get_board_matrix(), 'X') && !has_three_in_arow(get_board_matrix(), 'O');
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O') {
        return moves;
    }

    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

MisereMinMaxPlayer::MisereMinMaxPlayer( std::string name, char symbol)
   :bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI){
}

char MisereMinMaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int MisereMinMaxPlayer::minmax(bgf::Board<char>& sim_board, int depth, bool is_maxmizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);

    bgf::Player<char>opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_lose(self_probe)) {
        return -10 + depth;
    }

    if (sim_board.is_lose(opp_probe)) {
        return 10 - depth;
    }

    if (sim_board.is_draw(self_probe)) {
        return 0;
    }

    static std::map<std::string, int> memo;

    std::string key;

    for (const auto& row : sim_board.get_board_matrix()) {
        key.append(row.begin(), row.end());
    }

    key += this->symbol;
    key += is_maxmizing ? '1' : '0';
    key += std::to_string(depth);

    auto found = memo.find(key);
    if (found != memo.end()) {
        return found->second;
    }

    if (is_maxmizing) {
        int best_score = std::numeric_limits<int>::min();

        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(this->symbol);

        for (const auto& move : moves) {
            sim_board.update_board(move);

            int score = minmax(sim_board, depth + 1, false);
            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return memo[key] = best_score;
    }

    else{
        int best_score = std::numeric_limits<int>::max();

        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());

        for (const auto& move : moves) {
            sim_board.update_board(move);

            int score = minmax(sim_board, depth + 1, true);
            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return memo[key] = best_score;

    }
}

std::optional<bgf::Move<char>> MisereMinMaxPlayer::choose_move() {
    const bgf::Board<char>*board = this->get_board_ptr();

    if (!board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();

    if (!sim_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidate = sim_board->get_valid_moves(this->symbol);

    if (candidate.empty()){
        return std::nullopt;
    }
    
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidate) {
        sim_board->update_board(move);

        int score = minmax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;

}

MisereConsoleUI::MisereConsoleUI()
  : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto create_player = [this](const std::string&lable, char symbol)->std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(lable);
        bgf::PlayerType type = prompt_player_type(lable);

        switch (type) {
            case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, 
                symbol);

            case bgf::PlayerType::AI: return std::make_shared<MisereMinMaxPlayer>(name, 
                symbol);

            case bgf::PlayerType::HUMAN: default: return std::make_shared<bgf::Player<char>>(name, 
                symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    while (true) {
        std::cout << "\n" << player.get_name() << "(" << player.get_symbol() << "), enter row and column (0 to 2): ";

        if (std::cin >> x >> y) {
            if (x >= 0 && x <= 2 && y >= 0 && y <= 2){
                return bgf::Move<char>(x,y,player.get_symbol());
            }

            std::cout <<"Invalid input. Enter numbers between 0 and 2.\n";
        }

        else{
            if (std::cin.eof()) {
                return std::nullopt;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            std::cout <<"Invalid input. Please enter numbers only.\n";
        }
    }
}