#include "Numerical_Game.h"
#include <iostream>
#include <limits>

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, Blank) {
}

bool NumericalBoard::sum_to_15(int a, int b, int c) {
    return a != Blank && b != Blank && c != Blank && a + b + c == 15;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != Blank) return false;
    if (num < 1 || num > 9 || used[num]) return false;

    bool player1_turn = (n_moves % 2 == 0);
    bool number_is_odd = (num % 2 == 1);
    if (player1_turn != number_is_odd) return false;

    board[x][y] = num;
    used[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    bool player1_moved_last = (n_moves % 2 == 1);
    bool player_is_p1 = (player.get_symbol() % 2 == 1);
    if (player1_moved_last != player_is_p1) return false;

    for (int i = 0; i < 3; i++) {
        if (sum_to_15(board[i][0], board[i][1], board[i][2])) return true; 
        if (sum_to_15(board[0][i], board[1][i], board[2][i])) return true; 
    }
    if (sum_to_15(board[0][0], board[1][1], board[2][2])) return true;      
    if (sum_to_15(board[0][2], board[1][1], board[2][0])) return true;     
    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    int parity = symbol % 2;

    for (int i = 0; i < rows; ++i) {
     for (int j = 0; j < columns; j++) {
         if (board[i][j] == Blank) {
             for (int n = 1; n <= 9; n++) {
              if (!used[n] && n % 2 == parity)
                  moves.emplace_back(i, j, n);
             }
         }
    }
    }
    return moves;
}

NumericalConsoleUI::NumericalConsoleUI(): bgf :: ConsoleUI<int>(3){

}

std::array<std::shared_ptr<bgf::Player<int>>,2>NumericalConsoleUI::setup_players(){

     auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label); if (type == bgf::PlayerType::AI)
            std::cout << "Smart AI is not available for this game. Using Random instead.\n";

        if (type == bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    };
return {
        create_player("Player 1 (odd numbers)", 1),
        create_player("Player 2 (even numbers)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool odd = (player.get_symbol() % 2 == 1);
    int x, y, num;

    std::cout << "\n" << player.get_name() << ", you use "
              << (odd ? "odd numbers (1 3 5 7 9)" : "even numbers (2 4 6 8)") << ".\n"
              << "Enter row, column (0 to 2) and number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, column and number: ";
    }
    return bgf::Move<int>(x, y, num);
}

