#include"FiveByFiveBoard.h"
#include <algorithm>
#include <iostream>
#include <limits>
//board
five_by_five_board::five_by_five_board():bgf::Board<char>(BOARD_SIZE,BOARD_SIZE,BLANK){}
bool five_by_five_board::update_board(const bgf::Move<char>&move){
    int x=move.get_x();
    int y=move.get_y();

    if(!this->in_bounds(x,y))return false;
    if(move.get_symbol() !='X' && move.get_symbol() !='O')return false;
    if(board[x][y] !=BLANK || n_moves>=MAX_MOVES)return false;
    board[x][y]=move.get_symbol();
    n_moves++;
    return true;
}
bool five_by_five_board::undo_move(const bgf::Move<char>&move){
    int x=move.get_x();
    int y=move.get_y();

    if(!this->in_bounds(x,y))return false;
    if(move.get_symbol() !='X' && move.get_symbol() !='O')return false;
    if( board[x][y]!=move.get_symbol() || n_moves<=0)return false;
    board[x][y]=BLANK;
    n_moves--;
    return true;
}
//count every 3 simillar
int five_by_five_board::count_lines(char symbol)const{
    int count =0;
    for(int i=0;i<BOARD_SIZE;i++){
        //horizontal
        for(int j=0;j<BOARD_SIZE;j++){
            if(j+2<BOARD_SIZE && 
            board[i][j]==symbol 
            && board[i][j+1]==symbol
             && board[i][j+2]==symbol){
                count++;
             }
             //vertical
              if(i+2<BOARD_SIZE && 
            board[i][j]==symbol 
            && board[i+1][j]==symbol
             && board[i+2][j]==symbol){
                count++;
             }
             //diagnoal from left to right
             if(i+2<BOARD_SIZE && j+2<BOARD_SIZE &&
                  board[i][j]==symbol &&
                    board [i+1][j+1]==symbol &&
                   board[i+2][j+2]==symbol){
                    count++;
                   }
                   //diagnoal from right to left
             if(i+2<BOARD_SIZE && j-2>=0 &&
                  board[i][j]==symbol &&
                    board [i+1][j-1]==symbol &&
                   board[i+2][j-2]==symbol){
                    count++;
                   }
        }
    }
    return count;
}

bool five_by_five_board::is_finished() const{
    return n_moves>=MAX_MOVES;
}
bool five_by_five_board::is_win(
    const bgf::Player<char>& player)const{
        if(!is_finished())return false;
        char symbol =player.get_symbol();
        char opponent;
        if(symbol=='X') opponent='O';
        else opponent='X';
        return count_lines(symbol)>count_lines(opponent);
    }

    bool five_by_five_board::is_lose(
    const bgf::Player<char>& player)const{
        if(!is_finished())return false;
        char symbol =player.get_symbol();
        char opponent;
        if(symbol=='X') opponent='O';
        else opponent='X';
        return count_lines(symbol)<count_lines(opponent);
    }

    bool five_by_five_board::is_draw(
    const bgf::Player<char>& player)const{
        if(!is_finished())return false;
        char symbol =player.get_symbol();
        char opponent;
        if(symbol=='X') opponent='O';
        else opponent='X';
        return count_lines(symbol)==count_lines(opponent);
    }

    std::unique_ptr<bgf::Board<char>>five_by_five_board::clone() const{
         return std::make_unique<five_by_five_board>(*this); }

   std::vector<bgf::Move<char>>five_by_five_board::get_valid_moves(char symbol)const{
    std:: vector<bgf::Move<char>>moves;
    if(is_finished())return moves;
    for(int i=0;i<BOARD_SIZE;i++){
       for(int j=0;j<BOARD_SIZE;j++) {
        if(board[i][j]==BLANK){
            moves.emplace_back(i,j,symbol);
        }
       }
    }
    return moves;
   }  
   //smart AI
   five_by_five_smartAI::five_by_five_smartAI(
    const std::string& name,char symbol):bgf::Player<char>(name,symbol,bgf::PlayerType::AI){}
    int five_by_five_smartAI::evaluate(const five_by_five_board& board,char ai_symbol)const{
        char opponent;
        if(ai_symbol=='X') opponent='O';
        else opponent='X';
        int score = 50*(board.count_lines(ai_symbol)-board.count_lines(opponent));
        int dx[4]={0,1,1,1};
        int dy[4]={1,0,1,-1};
        for(int i=0;i<BOARD_SIZE;i++){
            for(int j=0;j<BOARD_SIZE;j++){
                for(int d=0;d<4;d++){
                    if(!board.in_bounds(i+2*dx[d],j+2*dy[d]))continue;
                    int mine=0,theirs=0;
                    for(int k=0;k<3;k++){
                        char c=board.get_cell(i+k*dx[d],j+k*dy[d]);
                        if(c==ai_symbol)mine++;
                        else if(c==opponent)theirs++;
                    }
                    if(theirs==0)score+=mine*mine;
                    if(mine==0)score+=theirs*theirs;

                    }
                }
            }
            return score;
        }
   
     
    
    int five_by_five_smartAI::minimax(
        const five_by_five_board & board,int depth,bool maxmizing,char ai_symbol,int ai_best_score,int opponent_best_score)const{
        char opponent;
        if(ai_symbol=='X') opponent='O';
        else opponent='X';
        if(board.is_finished()) {
        int ai_lines = board.count_lines(ai_symbol);
        int opponent_lines = board.count_lines(opponent);
       if(ai_lines > opponent_lines) return 10000 + depth;
       if(ai_lines < opponent_lines)return -10000 - depth;
       return 0;
}

if(depth == 0)
    return evaluate(board,ai_symbol);

         char current_symbol= maxmizing ? ai_symbol:opponent;
         auto moves= board.get_valid_moves(current_symbol);
         if(maxmizing){
         int best_score=-100000;
         for(const auto& move:moves){
            five_by_five_board next_board=board;
            if(!next_board.update_board(move))continue;
            int score=minimax(
                next_board,
                depth -1,
                false,
                ai_symbol,
                ai_best_score,
                opponent_best_score
            );
            best_score=std::max(best_score,score);
            ai_best_score=std::max(ai_best_score,best_score);
            if(opponent_best_score<=ai_best_score)break;
         }
        return best_score;
        }
         
   else{
         int best_score=100000;
         for(const auto& move:moves){
            five_by_five_board next_board=board;
            if(!next_board.update_board(move))continue;
            int score=minimax(
                next_board,
                depth -1,
                true,
                ai_symbol,
                ai_best_score,
                opponent_best_score
            );
            best_score=std::min(best_score,score);
            opponent_best_score=std::min(opponent_best_score,best_score);
            if(opponent_best_score<=ai_best_score)break;
         }
         

         return best_score;
        }
    }

//choose AI move

std::optional<bgf::Move<char>> five_by_five_smartAI::choose_move(){
 const auto* board_ptr= dynamic_cast<const five_by_five_board*>(this->get_board_ptr());
   
 if(! board_ptr)return std::nullopt;
 auto moves=board_ptr->get_valid_moves(this->symbol);
 if(moves.empty())return std::nullopt;
 int best_score=-100000;
 std::optional<bgf::Move<char>>best_move;
  for(const auto& move: moves){
    five_by_five_board next_board=*board_ptr;
    if(!next_board.update_board(move))continue;
    int score=minimax(next_board,MAX_DEPTH-1,false,this->symbol,-100000,100000);
    if(score>best_score){
        best_score=score;
        best_move=move;
    }
  }
  return best_move;
}
//UI
five_by_five_UI::five_by_five_UI(): bgf::ConsoleUI<char>(3){}
std::array<std::shared_ptr<bgf::Player<char>>,2>five_by_five_UI::setup_players(){
    auto create_player=[this](const std::string& label,char symbol )-> std::shared_ptr<bgf::Player<char>>{
        std::string name= prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch(type){
            case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name,symbol);
            case bgf::PlayerType::AI:
            return std::make_shared<five_by_five_smartAI>(name,symbol);
            case bgf::PlayerType::HUMAN:
            default:
            return std::make_shared<bgf::Player<char>>(
                name,symbol,bgf::PlayerType::HUMAN);
            }
        };
        return{
            create_player("PLayerX",'X'),
            create_player("PLayerO",'O')
        };
    }

std::optional<bgf::Move<char>>five_by_five_UI::get_human_move(const bgf::Player<char>& player){
    int x,y;
    std::cout<<"\n"<<player.get_name()<<" ("<<player.get_symbol()<<")"<<",enter row. and column(0 to 4): ";
    while(!(std::cin>>x>>y)||x<0 || x>=BOARD_SIZE||y<0 || y>=BOARD_SIZE){
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
        std::cout<<"Invalid input.Enter two numbers between 0 and 4:";}
        return bgf::Move<char>(x,y,player.get_symbol());
    }




        
    