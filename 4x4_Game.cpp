#include "4x4_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
   const char start[4] [4]={
        {'O', 'X', 'O', 'X'},
        {' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' '},
        {'X', 'O', 'X', 'O'}
   };

for(int i=0; i<4;i++){
    for(int j=0; j<4;j++){
        board[i][j]=start[i][j];
        
    }
}
    n_moves =0;

    position_counts[position_key()]=1;
}


std::string FourByFourBoard::position_key()const{
    std::string key;

    for(const auto & row:board){
        for (char column:row) key +=column;
    key += static_cast<char>('0'+(n_moves%2));
        
    }
    return key;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    //must have an origin
    if (!move.has_origin()){
        return false;
    }

    int from_x=*move.get_from_x();
    int from_y=*move.get_from_y();

    //check boundaries
    if(!in_bounds(to_x,to_y)|| !in_bounds(from_x,from_y)){
        return false;
    }
    
    //source and dest must contain the play is piece
    if(board[from_x][from_y]!= sym || board[to_x][to_y] !=BLANK) return false;

    

    // only horizontal or vertical movement
    int Distance = abs(to_x-from_x)+ abs(to_y-from_y);

    if (Distance !=1) return false;

    //move the piece
    board[from_x][from_y]=BLANK;
    board[to_x][to_y]= sym;
    ++n_moves;

    ++position_counts[position_key()];
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    
    if(!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();

    int from_x= *move.get_from_x();
    int from_y=*move.get_from_y();

    char sym = move.get_symbol();
    if (!in_bounds(to_x, to_y) || ! in_bounds(from_x,from_y)) {
        return false;
    } 
    
    if(board[to_x][to_y]!= sym || board[from_x][from_y] != BLANK) return false;

    auto it = position_counts.find(position_key());

    if (it != position_counts.end() && --it->second<=0) {
       position_counts.erase(it);
    }
   
    board[to_x][to_y] = BLANK;
    board[from_x][from_y]=sym;

    --n_moves;
    return true;
}

bool  FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    auto Win = [&](int r1, int c1, int r2, int c2, int r3, int c3) {
        return board[r1][c1] == s && board[r2][c2] == s && board[r3][c3] == s;
};
    for(int i=0;i<4;i++){
        if(Win(i,0,i,1,i,2)|| Win(i,1,i,2,i,3)){return true;}
        if(Win(0,i,1,i,2,i)||Win(1,i,2,i,3,i)){return true;}
    }

return Win(0 ,0,1,1,2,2)||Win(1,0,2,1,3,2)||Win(0,3,1,2,2,1)||Win(1,2,2,1,3,0)||
       Win(1,1,2,2,3,3)||Win(0,1,1,2,2,3)|| Win(0,2,1,1,2,0)||Win(1,3,2,2,3,1);
 
}




bool  FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;

    auto it = position_counts.find(position_key());
    return it != position_counts.end() && it -> second >=3;

   
}




std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>>FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    const int dx[] ={-1,1,0,0};
    const int dy[]={0,0,-1,1};

    

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (board[i][j] != symbol) continue; 

            for (int k=0; k<4;k++){
                int new_X = i+dx[k];
                int new_y= j+dy[k];

                if(in_bounds(new_X,new_y)&& board[new_X][new_y]==BLANK){
                    moves.emplace_back(new_X,new_y,symbol,i,j);
                }
            }
        }
    }
    return moves;
}




namespace {
// heuristic: نوافذ من 3 فيها قطعتين ليا + فاضية - نفس الكلام للخصم
int evaluate(const Board<char>& b, char me, char opp) {
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int score = 0;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            for (auto& d : dirs) {
                int r2 = r + 2 * d[0], c2 = c + 2 * d[1];
                if (!b.in_bounds(r2, c2)) continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char ch = b.get_cell(r + k * d[0], c + k * d[1]);
                    if (ch == me) ++mine;
                    else if (ch == opp) ++theirs;
                }
                if (mine == 2 && theirs == 0) score += 5;
                if (theirs == 2 && mine == 0) score -= 5;
            }
    return score;
}
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::minimax(Board<char>& b, int depth, int alpha, int beta,
                                     bool maximizing,
                                     const Player<char>& self,
                                     const Player<char>& opp) const {
    if (b.is_win(self)) return 1000 + depth;
    if (b.is_win(opp))  return -1000 - depth;
    if (b.is_draw(self)) return 0;
    if (depth == 0) return evaluate(b, self.get_symbol(), opp.get_symbol());

    char mover = maximizing ? self.get_symbol() : opp.get_symbol();
    auto moves = b.get_valid_moves(mover);
    if (moves.empty()) return 0;

    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();
    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, depth - 1, alpha, beta, !maximizing, self, opp);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, score); }
        else            { best = std::min(best, score); beta  = std::min(beta, score); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;

    auto moves = real->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    auto sim = real->clone();
    FourByFourMinimaxPlayer self(name, symbol);
    FourByFourMinimaxPlayer opp("opponent", opponent_symbol());

    const int DEPTH = 4;
    int best_score = std::numeric_limits<int>::min();
    Move<char> best_move = moves[0];

    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, DEPTH - 1,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(),
                            false, self, opp);
        sim->undo_move(m);
        if (score > best_score) { best_score = score; best_move = m; }
    }
    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(4) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x,to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter From (x , y) and To (x , y) ";

    while (!(std::cin >> from_x >> from_y>>to_x>>to_y) || from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3 || to_x<0 ||to_y<0||to_x>3|| to_y>3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter: from_x from_y to_x to_y (each 0-3): ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(),from_x,from_y);
}

