//Memory_Game.cpp
#include "Memory_Game.h"

#include <iostream>
#include <limits>

MemoryBoard::MemoryBoard()
    :bgf::Board<char>(3, 3, BLANK) {
    }

bool MemoryBoard::update_board(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();

    if(!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;

    return true;
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; i++){
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;

    for (int i = 0; i < rows; i++){
        for (int j = 0; j < columns; j++) {
            if (display[i][j] != BLANK) {
                display[i][j] = HIDDEN;
            }
        }
    }

    return display;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)) {
            return true;
        }
    }

    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
        (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

MemoryConsoleUI::MemoryConsoleUI()
    :bgf::ConsoleUI<char>(3){
    }

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name;

        std::cout <<"Enter " << label << " name: ";
        std::getline(std::cin >> std::ws, name);

        int choice;

        std::cout << "Choose " << label << " Type:\n" << "1.Human\n" << "2.Random Computer\n";

        while (!(std::cin >> choice) || choice <1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2){
            return std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol
            );
        }

        return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x,y;
    
    std::cout << "\n" << player.get_name() << "(" << player.get_symbol() << "), enter row and column (0 to 2): ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        return std::nullopt;
    }

    if (x < 0 || x > 2 || y < 0 || y > 2) {
        return std::nullopt;
    }

    return bgf::Move<char>(x,y,player.get_symbol());
}
