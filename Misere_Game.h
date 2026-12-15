#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <limits>

class MisereBoard : public bgf::Board<char> {
    private:
    static const char BLANK = ' ';

    public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MisereMinMaxPlayer : public bgf::Player<char> {
    private:
    char opponent_symbol() const;

    int minmax(bgf::Board<char>& sim_board, int depth, bool is_maxmizing) const;

    public:
    MisereMinMaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereConsoleUI : public bgf::ConsoleUI<char> {
    public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};