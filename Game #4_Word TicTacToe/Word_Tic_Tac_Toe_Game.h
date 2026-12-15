#pragma once
#include"BoardGame_Framework.h"
#include<set>
class Word_Tic_Tac_Toe_Board:public bgf::Board<char> 
{
private:
	inline static const int Board_Size = 3;
	inline static const char space = ' ';
	inline static const int Max_Moves = 9;
	inline static const int Row_Sequence = 3;
	std::set<std::string> words;
public:
	Word_Tic_Tac_Toe_Board();
	bool update_board(const bgf::Move<char>& move) override; 
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;
	bool undo_move(const bgf::Move<char>& move)override;
	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class Word_Tic_Tac_Toe_AIPlayer : public bgf::Player<char> 
{
private:
	inline static const int Max_Depth = 2;
	int minimax(Word_Tic_Tac_Toe_Board& sim, int depth, int alpha, int beta, bool is_maximizing) const;
public:
	Word_Tic_Tac_Toe_AIPlayer(std::string name);
	std::optional<bgf::Move<char>> choose_move() override;
};

class Word_Tic_Tac_Toe_UI :public bgf::ConsoleUI<char> 
{
public:
	Word_Tic_Tac_Toe_UI();
	void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

