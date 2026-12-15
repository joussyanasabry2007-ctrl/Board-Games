#include "FourInARow_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(ROW_COUNT, COLUMN_COUNT, BLANK_CELL) {
}

int FourInARowBoard::find_lowest_empty_row(int column) const {
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK_CELL) {
            return row;
        }
    }
    return -1;
}

int FourInARowBoard::find_top_filled_row(int column) const {
    for (int row = 0; row < rows; ++row) {
        if (board[row][column] != BLANK_CELL) {
            return row;
        }
    }
    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();
    char player_symbol = move.get_symbol();

    if (column < 0 || column >= columns || (player_symbol != 'X' && player_symbol != 'O')) {
        return false;
    }

    int row = find_lowest_empty_row(column);
    if (row == -1) {
        return false;
    }

    board[row][column] = player_symbol;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int column = move.get_y();
    if (column < 0 || column >= columns) {
        return false;
    }

    int row = find_top_filled_row(column);
    if (row == -1) {
        return false;
    }

    board[row][column] = BLANK_CELL;
    --n_moves;
    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char player_symbol = player.get_symbol();
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != player_symbol) {
                continue;
            }
            for (const auto& direction : directions) {
                int end_row = row + 3 * direction[0];
                int end_column = column + 3 * direction[1];
                if (!in_bounds(end_row, end_column)) {
                    continue;
                }
                int matching_count = 1;
                for (int step = 1; step < 4; ++step) {
                    if (board[row + step * direction[0]][column + step * direction[1]] == player_symbol) {
                        ++matching_count;
                    }
                }
                if (matching_count == 4) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int column = 0; column < columns; ++column) {
        int row = find_lowest_empty_row(column);
        if (row != -1) {
            moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol, int search_depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), search_depth(search_depth) {
}

int FourInARowMinimaxPlayer::evaluate_board(const std::vector<std::vector<char>>& matrix) const {
    int row_count = static_cast<int>(matrix.size());
    int column_count = static_cast<int>(matrix[0].size());
    const int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int total_score = 0;

    for (int row = 0; row < row_count; ++row) {
        if (matrix[row][column_count / 2] == symbol) total_score += 3;
    }

    for (int row = 0; row < row_count; ++row) {
        for (int column = 0; column < column_count; ++column) {
            for (const auto& direction : directions) {
                int end_row = row + 3 * direction[0];
                int end_column = column + 3 * direction[1];
                if (end_row < 0 || end_row >= row_count || end_column < 0 || end_column >= column_count) {
                    continue;
                }
                int my_count = 0;
                int opponent_count = 0;
                for (int step = 0; step < 4; ++step) {
                    char cell = matrix[row + step * direction[0]][column + step * direction[1]];
                    if (cell == symbol) ++my_count;
                    else if (cell == opponent_symbol()) ++opponent_count;
                }
                if (my_count > 0 && opponent_count > 0) continue;
                if (my_count == 3) total_score += 5;
                else if (my_count == 2) total_score += 2;
                if (opponent_count == 3) total_score -= 5;
                else if (opponent_count == 2) total_score -= 2;
            }
        }
    }
    return total_score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& simulation_board, int depth_left, int best_for_me, int best_for_opponent, bool my_turn) const {
    bgf::Player<char> my_probe("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("opponent", opponent_symbol(), bgf::PlayerType::AI);
    const int WIN_SCORE = 100000;

    if (simulation_board.is_win(my_probe)) return WIN_SCORE + depth_left;
    if (simulation_board.is_win(opponent_probe)) return -WIN_SCORE - depth_left;

    char current_symbol = my_turn ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = simulation_board.get_valid_moves(current_symbol);
    if (moves.empty()) return 0;
    if (depth_left == 0) return evaluate_board(simulation_board.get_board_matrix());

    int center_column = simulation_board.get_columns() / 2;
    std::sort(moves.begin(), moves.end(), [center_column](const bgf::Move<char>& first, const bgf::Move<char>& second) {
        return std::abs(first.get_y() - center_column) < std::abs(second.get_y() - center_column);
    });

    int turn_best_score = my_turn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        simulation_board.update_board(move);
        int score = minimax(simulation_board, depth_left - 1, best_for_me, best_for_opponent, !my_turn);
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

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> simulation_board = real_board->clone();
    if (!simulation_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = simulation_board->get_valid_moves(symbol);
    int center_column = simulation_board->get_columns() / 2;
    std::sort(moves.begin(), moves.end(), [center_column](const bgf::Move<char>& first, const bgf::Move<char>& second) {
        return std::abs(first.get_y() - center_column) < std::abs(second.get_y() - center_column);
    });

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        simulation_board->update_board(move);
        int score = minimax(*simulation_board, search_depth - 1, best_score, std::numeric_limits<int>::max(), false);
        simulation_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(1) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (X)", 'X'),
        create_player("Player 2 (O)", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter a column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    return bgf::Move<char>(0, column, player.get_symbol());
}
