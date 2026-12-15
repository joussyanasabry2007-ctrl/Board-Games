#include "SUS_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>


SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK_CELL) {
}

int SUSBoard::count_sus_through(int row, int column) const {
    int sus_count = 0;

    if (board[row][0] == 'S' && board[row][1] == 'U' && board[row][2] == 'S')
        ++sus_count;

    if (board[0][column] == 'S' && board[1][column] == 'U' && board[2][column] == 'S')
        ++sus_count;

    if (row == column &&
        board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S')
        ++sus_count;

    if (row + column == 2 &&
        board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S')
        ++sus_count;

    return sus_count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char player_symbol = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != BLANK_CELL || (player_symbol != 'S' && player_symbol != 'U')) {
        return false;
    }

    board[row][column] = player_symbol;
    ++n_moves;

    (player_symbol == 'S' ? letter_s_score : letter_u_score) += count_sus_through(row, column);
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();

    if (!in_bounds(row, column) || board[row][column] == BLANK_CELL) {
        return false;
    }

    (board[row][column] == 'S' ? letter_s_score : letter_u_score) -= count_sus_through(row, column);
    board[row][column] = BLANK_CELL;
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    char my_symbol = player.get_symbol();
    char opponent_letter = (my_symbol == 'S') ? 'U' : 'S';
    return is_full() && get_score(my_symbol) > get_score(opponent_letter);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    char my_symbol = player.get_symbol();
    char opponent_letter = (my_symbol == 'S') ? 'U' : 'S';
    return is_full() && get_score(my_symbol) < get_score(opponent_letter);
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return is_full() && letter_s_score == letter_u_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK_CELL) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}


SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int SUSMinimaxPlayer::minimax(SUSBoard& simulation_board, bool my_turn, int best_for_me, int best_for_opponent) const {
    char current_symbol = my_turn ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = simulation_board.get_valid_moves(current_symbol);

    if (moves.empty()) {
        return simulation_board.get_score(symbol) - simulation_board.get_score(opponent_symbol());
    }

    int turn_best_score = my_turn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        simulation_board.update_board(move);
        int score = minimax(simulation_board, !my_turn, best_for_me, best_for_opponent);
        simulation_board.undo_move(move);

        if (my_turn) {
            turn_best_score = std::max(turn_best_score, score);
            best_for_me = std::max(best_for_me, turn_best_score);
        }
        else {
            turn_best_score = std::min(turn_best_score, score);
            best_for_opponent = std::min(best_for_opponent, turn_best_score);
        }
        if (best_for_me >= best_for_opponent) break;
    }
    return turn_best_score;
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const auto* real_board = dynamic_cast<const SUSBoard*>(get_board_ptr());
    if (!real_board) return std::nullopt;

    SUSBoard simulation_board = *real_board;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : simulation_board.get_valid_moves(symbol)) {
        simulation_board.update_board(move);
        int score = minimax(simulation_board, false, best_score, std::numeric_limits<int>::max());
        simulation_board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


SUSConsoleUI::SUSConsoleUI(std::shared_ptr<const SUSBoard> board)
    : bgf::ConsoleUI<char>(3), sus_board(std::move(board)) {
}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    std::cout << "Score  ->  S: " << sus_board->get_score('S')
        << "   U: " << sus_board->get_score('U') << "\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (S)", 'S'),
        create_player("Player 2 (U)", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> column) || row < 0 || row > 2 || column < 0 || column > 2) {
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}