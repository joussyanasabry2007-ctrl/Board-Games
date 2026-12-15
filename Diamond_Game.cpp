#include "Diamond_Game.h"

#include <algorithm>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <limits>
#include <utility>

namespace {
    bool is_diamond_position(int row, int col) {
        return row >= 0 && row < 7 && col >= 0 && col < 7 && std::abs(row - 3) + std::abs(col -3) <= 3;
    }

    struct LineSegment {
        int direction;
        std::vector<std::pair<int, int>> cells;
    };


    std::vector<LineSegment> build_all_segments(int length) {
        std::vector<LineSegment> segments;

        const int directions[4][2] = {
            {0, 1}, {1, 0}, {1, 1}, {1, -1},
        };

        for (int d = 0; d < 4; d++) {
            int dr = directions[d][0];
            int dc = directions[d][1];

            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 7; col++) {
                    LineSegment segment;
                    segment.direction = d;

                    bool valid = true;

                    for (int k = 0; k < length; k++) {
                        int r = row + k * dr;
                        int c = col + k * dc;

                        if (!is_diamond_position(r, c)) {
                            valid = false; 
                            break;
                        }

                        segment.cells.emplace_back(r, c);
                    }

                    if (valid) {
                        segments.push_back(segment);
                    } 
                }
            }
        }

        return segments;
    }

    const std::vector<LineSegment>& get_all_segments(int length) {
        static const std::vector<LineSegment> three_segments = build_all_segments(3);
        static const std::vector<LineSegment> four_segments = build_all_segments(4);

        return (length == 3) ? three_segments : four_segments;
    }

    int count_common_cells(const LineSegment& first, const LineSegment& second) {
        int count = 0;
        for (const auto& a : first.cells) {
            for (const auto& b : second.cells) {
                if (a == b){
                    ++count;
                }
            }
        }

        return count;
    }

    std::vector<LineSegment> get_segments(const std::vector< std::vector<char> >& matrix, char symbol, int length) {
        std::vector<LineSegment> segments;

        for (const auto& segment : get_all_segments(length)) {
            bool full = std::all_of(segment.cells.begin(), segment.cells.end(),[&](const std::pair<int, int>& cell) {
                return matrix[cell.first][cell.second] == symbol;
            });

            if (full) {
                segments.push_back(segment);
            }
        }

        return segments;
    }

    const int WIN_SCORE = 100000000;
    const int TIME_LIMIT_MS = 1000;

    using Mask = std::uint64_t;

    Mask cell_bit(int row, int col) {
        return Mask(1) << (row * 7 + col);
    }

    int count_bits(Mask mask) {
        return static_cast<int>(std::bitset<64>(mask).count());
    }

    const std::vector<Mask>& winning_patterns() {
        static const std::vector<Mask> patterns = [] {
            std::vector<Mask> result;

            for (const auto& three : get_all_segments(3)) {
                for (const auto& four : get_all_segments(4)) {
                    if (three.direction == four.direction || count_common_cells(three, four) != 1) {
                        continue;
                    }

                    Mask pattern = 0;
                    for(const auto& c : three.cells) pattern |= cell_bit(c.first, c.second);
                    for(const auto& c : four.cells) pattern |= cell_bit(c.first, c.second);
                    result.push_back(pattern);
                }
            }

            std::sort(result.begin(), result.end()), result.erase(std::unique(result.begin(), result.end()), result.end());
            return result;
        }();

        return patterns;
    }

    Mask symbol_mask(const std::vector<std::vector<char>>& matrix, char symbol) {
        Mask mask = 0;

        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 7; col++) {
                if (matrix[row][col] == symbol) {
                    mask |= cell_bit(row, col);
                }
            }
        }
        return mask;
    }

    bool completes_pattern(Mask marks) {
        for (Mask pattern : winning_patterns()) {
            if ((marks& pattern) == pattern) {
                return true;
            }
        }
        return false;
    }

    int heuristic(Mask own, Mask opponent) {
        static const int weights[7] = { 0, 1, 6, 30, 150, 900, 0};
        int score = 0;

        for (Mask pattern : winning_patterns()) {
            if ((pattern & opponent) == 0) {
                score += weights[count_bits(pattern & own)];
            }

            else if ((pattern & own) == 0) {
                score -= weights[count_bits(pattern & opponent)];
            }
        }

        return score;
    }

    void order_moves(std::vector<bgf::Move<char>>& moves) {
        static const std::vector<int> importance = [] {
            std::vector<int> result(49, 0);

            for (Mask pattern : winning_patterns()) {
                for (int i = 0; i < 49; i++) {
                    if (pattern & (Mask(1) << i)) {
                        ++result[i];
                    }
                }
            }
            return result;
        }();

        std::stable_sort (moves.begin(), moves.end(), [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            return importance[a.get_x() * 7 + a.get_y()] > importance[b.get_x() * 7 + b.get_y()];
        });
    }

    std::chrono::steady_clock::time_point search_deadline;
    int depth_limit = 1;
    bool time_is_up = false;
}


DiamondBoard::DiamondBoard()
  :bgf::Board<char>(7, 7, BLANK) {
}

bool DiamondBoard::is_valid_cell(int row, int col) const{
    return is_diamond_position(row, col);
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!is_valid_cell(x, y) || board[x][y] != BLANK || (symbol != 'X' && symbol != 'O')) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;

    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!is_valid_cell(x, y) || board[x][y] != symbol || (symbol != 'X' && symbol != 'O')) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;

    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return has_winning_pattern(player.get_symbol());
}

bool DiamondBoard::has_winning_pattern(char symbol) const{
    std::vector<LineSegment> three_lines = get_segments(board, symbol, 3);
    std::vector<LineSegment> four_lines = get_segments(board, symbol, 4);

    for (const auto& three : three_lines) {
        for (const auto& four : four_lines) {
            if (three.direction == four.direction) {
                continue;
            }

            if (count_common_cells(three, four) == 1) {
                return true;
            }
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    (void) player;

    return n_moves == 25 && !has_winning_pattern('X') && !has_winning_pattern('O');
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O') {
        return moves;
    }

    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (is_valid_cell(i,j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

DiamondMinimaxPlayer::DiamondMinimaxPlayer( std::string name, char symbol )
   :bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI){
}

char DiamondMinimaxPlayer::opponent_symbol() const{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::evaluate_board(const DiamondBoard& sim_board) const {
    const auto& matrix = sim_board.get_board_matrix();

    return heuristic(symbol_mask(matrix, symbol), symbol_mask(matrix, opponent_symbol()));
}

int DiamondMinimaxPlayer::minimax(DiamondBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (std::chrono::steady_clock::now() >= search_deadline) {
        time_is_up = true;
        return 0;
    }

    char last = is_maximizing ? opponent_symbol() : symbol;

    if (sim_board.has_winning_pattern(last)) {
        return (last == symbol) ? WIN_SCORE - depth : -WIN_SCORE + depth;
    }

    if (sim_board.get_n_moves() == 25) {
        return 0;
    }

    if (depth >= depth_limit) {
        return evaluate_board(sim_board);
    }

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(is_maximizing ? symbol : opponent_symbol());
    order_moves(moves);

    int best = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }

        if (beta <= alpha || time_is_up) {
            break;
        }
    }

    return best;

}

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>*current = get_board_ptr();

    if (!current) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> copy = current->clone();

    DiamondBoard*sim_board = dynamic_cast<DiamondBoard*>(copy.get());
    if (!sim_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);

    if(candidates.empty()) {
        return std::nullopt;
    }
    order_moves(candidates);

    std::cout << get_name() << " is thinking...\n";

    for (char mark : { symbol, opponent_symbol() }) {
        Mask marks = symbol_mask(sim_board->get_board_matrix(), mark);

        for (const auto& move : candidates) {
            if (completes_pattern(marks | cell_bit(move.get_x(), move.get_y()))) {
                return bgf::Move<char>(move.get_x(), move.get_y(), symbol);
            }
        }
    }

    search_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(TIME_LIMIT_MS);
    time_is_up = false;

    bgf::Move<char> best_move = candidates.front();

    for (depth_limit = 1; depth_limit <= MAX_DEPTH && !time_is_up; ++depth_limit) {
        int alpha = std::numeric_limits<int>::min();
        const int beta = std::numeric_limits<int>::max();
        bgf::Move<char> depth_best = candidates.front();

        for (const auto& move : candidates) {
            sim_board->update_board(move);
            int score = minimax(*sim_board, 1, alpha, beta, false);
            sim_board->undo_move(move);

            if (time_is_up) {
                break;
            }

            if (score > alpha) {
                alpha = score;
                depth_best = move;
            }
        }

        if (!time_is_up) {
            best_move = depth_best;

            auto it = std::find_if(candidates.begin(), candidates.end(), [&](const bgf::Move<char>& m) {
                    return m.get_x() == best_move.get_x() && m.get_y() == best_move.get_y();
                });
            std::rotate(candidates.begin(), it, it + 1);
        }
    }

    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI()
  : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const{
    if (matrix.size() != 7) {
        return;
    }

    std::cout<<"\n     DIAMOND TIC-TAC-TOC\n\n:";
    
    for (int row = 0; row < 7; row++) {
        int radius = 3 - std::abs(row - 3);

        int first_col = 3 - radius;
        int last_col = 3 + radius;

        std::cout<<std::string((3 - radius) * 5, ' ');
        std::cout<<"Row" << row << " ";

        for (int col = first_col; col <= last_col; col++) {
            std::cout << "[" << col <<":" << matrix[row][col] << "]";
        }

        std::cout <<"\n\n";
    }

}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& lable, char symbol)-> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(lable);
        bgf::PlayerType type = prompt_player_type(lable);

        switch (type) {
            case bgf::PlayerType::RANDOM: return std::make_shared<bgf::RandomPlayer<char>>(name, 
                symbol);

            case bgf::PlayerType::AI: return std::make_shared<DiamondMinimaxPlayer>(name, 
                symbol);

            case bgf::PlayerType::HUMAN: default: 
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    DiamondBoard validation_board;

    while (true) {
        std::cout << "Enter the row and column in the board.\n";
        std::cout << "\n" << player.get_name() << "(" << player.get_symbol() << "), enter row and column (0 to 6): ";

        if (!(std::cin >> row >> col)) {
            if (std::cin.eof()){
                return std::nullopt;
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            std::cout <<"Invalid input. Enter numbers only.\n";
            continue;
        }

        if (!validation_board.is_valid_cell(row, col)) {
            std::cout << "Invalid cell! Choose a cell inside the diamond.\n";

            continue;
        }

        return bgf::Move<char>(row, col, player.get_symbol());
    }
}