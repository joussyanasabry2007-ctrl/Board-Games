#include "Memory_Game.h"
#include <memory>

int main() {
    auto board = std::make_shared<MemoryBoard>();
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();

    return 0;
}