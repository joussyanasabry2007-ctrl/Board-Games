#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK_CELL = ' ';
    static constexpr int ROW_COUNT = 6;
    static constexpr int COLUMN_COUNT = 7;

    int find_lowest_empty_row(int column) const;
    int find_top_filled_row(int column) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    int search_depth;

    char opponent_symbol() const { return symbol == 'X' ? 'O' : 'X'; }
    int evaluate_board(const std::vector<std::vector<char>>& matrix) const;
    int minimax(bgf::Board<char>& simulation_board, int depth_left, int best_for_me, int best_for_opponent, bool my_turn) const;

public:
    FourInARowMinimaxPlayer(std::string name, char symbol, int search_depth = 6);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
