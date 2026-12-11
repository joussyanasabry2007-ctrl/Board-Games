#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK_CELL = ' ';
    int letter_s_score = 0;
    int letter_u_score = 0;

    int count_sus_through(int row, int column) const;
    bool is_full() const { return n_moves == rows * columns; }

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const { return symbol == 'S' ? letter_s_score : letter_u_score; }
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const { return symbol == 'S' ? 'U' : 'S'; }
    int minimax(SUSBoard& simulation_board, bool my_turn, int best_for_me, int best_for_opponent) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<const SUSBoard> sus_board;

public:
    explicit SUSConsoleUI(std::shared_ptr<const SUSBoard> board);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};