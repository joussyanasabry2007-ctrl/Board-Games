#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Memory_Game.h"
#include "Pyramid_Game.h"
#include "Infinity_Game.h"
#include "4x4_Game.h"
#include <iostream>
#include <limits>

/*void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
*/
template <typename T, typename BoardType,typename UIType>
void play_game() {
    auto ui = std::make_shared<UIType>();
    auto board = std::make_shared<BoardType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game (board, players, ui);
    game.run();
}
int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Infinity_Game\n"
            << "2. Memory_Game\n"
            <<"3. Pyramid_Game\n"
            <<"4. 4x4_Game\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_game<char,InfinityBoard,InfinityConsoleUI>();
            break;
        case 2:
            play_game <char, MemoryBoard ,MemoryConsoleUI>();
            break;
        case 3:
            play_game <char, PyramidBoard ,PyramidConsoleUI>();
            break;
        case 4:
            play_game <char, FourByFourBoard ,FourByFourConsoleUI>();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    
    return 0;
}