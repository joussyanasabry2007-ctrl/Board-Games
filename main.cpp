#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "Pyramid_Game.h"
#include "Infinity_Game.h"
#include "4x4_Game.h"

#include "FiveByFiveBoard.h"
#include "Word_board_Game.h"
#include "SUS_Game.h"
#include "Numerical_Game.h"
#include "FourInARow_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"

#include <iostream>
#include <limits>
#include <memory>

//all games
template <typename T, typename BoardType, typename UIType> void play_game() {
    auto ui = std::make_shared<UIType>();
    auto board = std::make_shared<BoardType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

//for SUS
void play_sus_game() {
    auto board = std::make_shared<SUSBoard>();
    auto ui = std::make_shared<SUSConsoleUI>(board);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                  << "      FCAI Board Games Menu\n"
                  << "==============================\n"
                  << " 1. Infinity Game\n"
                  << " 2. Memory Game\n"
                  << " 3. Pyramid Game\n"
                  << " 4. 4x4 Game\n"
                  << " 5. Five by Five\n"
                  << " 6. Word Game\n"
                  << " 7. SUS Game\n"
                  << " 8. Numerical Tic-Tac-Toe\n"
                  << " 9. Four in a Row\n"
                  << " 10. Misere\n"
                  << " 11. Diamond\n"
                  << " 0. Exit\n"
                  << "Choose a game: "; 

        int choice;
        
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Try again.\n";
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0) {
            std::cout << "Goodbye!\n";
            break;
        }

        switch(choice) {
    
        case 1:
            play_game<char, InfinityBoard, InfinityConsoleUI>();
            break;

        case 2:
            play_game<char, MemoryBoard, MemoryConsoleUI>();
            break;

        case 3:
            play_game<char, PyramidBoard, PyramidConsoleUI>();
            break;

        case 4:
            play_game<char, FourByFourBoard, FourByFourConsoleUI>();
            break;

        case 5:
            play_game<char, five_by_five_board, five_by_five_UI>();
            break;

        case 6:
            play_game<char, WordBoard, WordConsoleUI>();
            break;

        case 7:
            play_sus_game();
            break;

        case 8:
            play_game<int, NumericalBoard, NumericalConsoleUI>();
            break;

        case 9:
            play_game<char, FourInARowBoard, FourInARowConsoleUI>();
            break;

        case 10:
            play_game<char, MisereBoard, MisereConsoleUI>();
            break;

        case 11:
            play_game<char, DiamondBoard, DiamondConsoleUI>();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
} 