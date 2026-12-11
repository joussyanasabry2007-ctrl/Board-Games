#pragma once
 
#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
  constexpr char BLANK = ' ';
   constexpr int MAX_MOVES=24;
    constexpr int BOARD_SIZE=5;
class five_by_five_board: public bgf::Board<char> {
private:
   

public:
    five_by_five_board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    int count_lines(char symbol)const;
    bool is_finished()const;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

//Smart AI
class five_by_five_smartAI :public bgf::Player<char>{
    private:
    static constexpr int MAX_DEPTH=4;
    int evaluate(const five_by_five_board & board,char ai_symbol)const;
    int minimax(
        const five_by_five_board & board,int depth ,bool maximizing,char ai_symbol,int ai_best_score,int opponent_best_score) const;
public:
 five_by_five_smartAI(const std::string& name, char symbol);
 std::optional<bgf::Move<char>> choose_move() override;
};
//UI
class five_by_five_UI : public bgf::ConsoleUI<char>{
    public:
    five_by_five_UI();
    std::array<std::shared_ptr<bgf::Player<char>>,2> setup_players() override;
 std::optional<bgf::Move<char>>get_human_move(const bgf::Player<char>& player)override;

};
     
