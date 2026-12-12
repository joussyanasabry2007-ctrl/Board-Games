#include"BoardGame_Framework.h"
#include "Word_board_Game.h"
#include <algorithm>
#include<cctype>
#include<fstream>
#include<string>
#include<random>
#include <iostream>
#include <limits>

// ==================== WordBoard ====================

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
        load_dictionary();
}
void WordBoard::load_dictionary(){
    std::ifstream file("dic.txt");
    if(!file.is_open()){
        std::cerr<<"Error:Could not open dic.txt\n";
        return;
    }
    std:: string word;
    while(file>>word){
        for(char& letter:word){
            letter=static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        }
        if(word.length()==3){
            dictionary.insert(word);
        }
    }
    file.close();
}
bool WordBoard::is_valid_word(const std:: string& word)const{
    return dictionary.find(word)!=dictionary.end();
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter=static_cast<char>(std::toupper( static_cast<unsigned char> (move.get_symbol())));
    if(!in_bounds(x,y)|| board[x][y]!=BLANK)return false;
    if(letter<'A'|| letter > 'Z')return false;
    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    char letter=static_cast<char>(std::toupper( static_cast<unsigned char> (move.get_symbol())));
    if(board[x][y]!= letter)return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    
    for (int i = 0; i < 3; ++i) {
       std::string row;
       std::string column;
       for(int j=0;j<3;++j){
        row+=board[i][j];
        column+=board[j][i];

       }
       if(is_valid_word(row)|| is_valid_word(column))return true;
}
    std::string diagonal1;
    std::string diagonal2;
    for(int i=0;i<3;++i){
        diagonal1+=board[i][i];
        diagonal2 += board[i][2-i];
    }
    return is_valid_word(diagonal1)|| is_valid_word(diagonal2);
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}
 bool WordBoard::is_lose( const bgf::Player<char>& player) const{return false;}

 std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
 }

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char letter) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
             for(char letter='A';letter<='Z';++letter){
                moves.emplace_back(i, j, letter);
            }
           }
        }
    }
    return moves;
}

 
// Helper functions

namespace {

int count_immediate_wins(
    bgf::Board<char>& board,
    const bgf::Player<char>& probe) {
    int count = 0;

    auto moves = board.get_valid_moves('\0');

    for (const auto& move : moves) {

        if (!board.update_board(move))
            continue;

        if (board.is_win(probe))
            ++count;
         board.undo_move(move);
    }
   return count;
}
}

int evaluate_board(
    bgf::Board<char>& board,
    const bgf::Player<char>& probe,
    bool maximizing_turn) {
    int wins = count_immediate_wins(board, probe);
    return maximizing_turn ? wins * 100 : -wins * 100;
}




// Minimax with Alpha-Beta Pruning
WordMinimaxPlayer::WordMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
int WordMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth, int alpha,int beta, bool is_maximizing) const {

    constexpr int WIN_SCORE = 100000;

    bgf::Player<char> probe("Word Check",'\0', bgf::PlayerType::HUMAN);

    if (sim_board.is_win(probe)) {
        return is_maximizing? -(WIN_SCORE + depth): WIN_SCORE + depth;
    }

    if (sim_board.is_draw(probe))
        return 0;

    if (depth == 0)
        return evaluate_board(sim_board, probe, is_maximizing);

    auto moves = sim_board.get_valid_moves('\0');

    if (is_maximizing) {

        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move))
                continue;
           int score = minimax(sim_board,depth - 1,alpha, beta,false );
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha)
                break;
        }

        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        if (!sim_board.update_board(move))
            continue;
          int score = minimax( sim_board, depth - 1, alpha, beta,true );
          sim_board.undo_move(move);
         best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);
        if (beta <= alpha)
            break;
         }

    return best_score;
}


// Choose best move

std::optional<bgf::Move<char>>
WordMinimaxPlayer::choose_move() {

    constexpr int SEARCH_DEPTH = 1;
    constexpr int WIN_SCORE = 100000;

    const bgf::Board<char>* current_board =
        this->get_board_ptr();

    if (!current_board)
        return std::nullopt;

    auto sim_board = current_board->clone();

    if (!sim_board)
        return std::nullopt;

    bgf::Player<char> probe(
        "Word Check",
        '\0',
        bgf::PlayerType::HUMAN
    );

    auto candidates = sim_board->get_valid_moves('\0');

    if (candidates.empty()) return std::nullopt;
    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    std::optional<bgf::Move<char>> best_move;
    for (const auto& move : candidates) {
        if (!sim_board->update_board(move))
            continue;

        int score;
        if (sim_board->is_win(probe))  score = WIN_SCORE;

        else  score = minimax( *sim_board, SEARCH_DEPTH, alpha, beta, false );
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }

        alpha = std::max(alpha, best_score);
    }

    return best_move;
}
// wordconsolUI
WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}


std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, '\0');
        case bgf::PlayerType::AI:{
            return std::make_shared<WordMinimaxPlayer>(name, '\0');
        }
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, '\0', bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1",'\0'),
        create_player("Player 2",'\0')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name() << ", enter x and y (0 to 2)and a letter(A-Z): ";

    while (!(std::cin >> x >> y>>letter) || x < 0 || x > 2 || y < 0 || y > 2 ||!std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter x and y (0 to 2)and a letter(A-Z):  ";
    }
     letter=static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}