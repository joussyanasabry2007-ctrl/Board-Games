#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
    private:
    static const char BLANK = ' ';

    public:
    DiamondBoard();

    bool is_valid_cell(int row, int col) const;
    
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    bool has_winning_pattern(char symbol) const;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondMinimaxPlayer : public bgf::Player<char> {
    private:
    enum { MAX_DEPTH = 6 };
    char opponent_symbol() const;

    int minimax(DiamondBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

    int evaluate_board(const DiamondBoard& sim_board) const;

    public:
    DiamondMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
    public:
    DiamondConsoleUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};