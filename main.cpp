#include"BoardGame_Framework.h"
#include"FiveByFiveBoard.h"
# include "Word_board_Game.h"
#include<iostream>
#include<memory>
#include<limits>
int main(){
    int choice;
    std::cout<<"GAME MENU\n\n";
    std::cout<<"1.Five By Five TIC TAC TOE\n";
    std::cout<<"2. Word TIC TAC TOE\n";
    std::cout<<"3. Exit\n";
    std::cout<<"Choose  a game:\n";
    while (!(std::cin >> choice) || choice < 1 || choice > 3) {
        std::cin.clear();
        std::cin.ignore(
        std::numeric_limits<std::streamsize>::max(), '\n' );
        std::cout << "invalid choice. choose 1, 2, or 3: ";
    }
    switch (choice) {
    case 1:{
        auto ui=std::make_shared<five_by_five_UI>();
         auto board=std::make_shared<five_by_five_board>();
       auto players=ui->setup_players();
       bgf::GameEngine<char>engine(board,players,ui);
      engine.run();
        break;
    }
    case 2:{
    auto ui =std::make_shared<WordConsoleUI>();
         auto board=std::make_shared<WordBoard>();
       auto players=ui->setup_players();
       bgf::GameEngine<char>engine(board,players,ui);
      engine.run();
      break;
    }
    case 3:{
       std::cout<<"الوداع يا صديقي";
        return 0;
    }
    return 0;
    
    }
}