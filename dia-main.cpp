#include "Diamond_Game.h"
#include <memory>

int main() {
    auto board = std::make_shared<DiamondBoard>();

    auto ui = std::make_shared<DiamondConsoleUI>();

    auto players = ui->setup_players();
    
    bgf::GameEngine<char> game(board, players, ui);

    game.run();

    return 0;
}