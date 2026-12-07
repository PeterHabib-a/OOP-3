#include "Numerical_Game.h"
#include"BoardGame_Framework.h"

//  NumericalBoard Class Implementation

NumericalBoard ::NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

bool NumericalBoard::used_numbers(int n) const {
	for (int i = 0; i < rows; ++i) {
		for (int j = 0; j < columns; ++j) {
			if (board[i][j] == n) {
				return true;
			}
		}
	}
	return false;
}


bool NumericalBoard::update_board(const bgf::Move<int>& move) {
	int x = move.get_x();
	int y = move.get_y();
	int sym = move.get_symbol();

	if (!in_bounds(x, y) || board[x][y] != BLANK) {
		return false;
	}
	if (sym < 1 || sym > 9 || used_numbers(sym)) {
		return false;
	}
	if (n_moves % 2 == 0 && sym % 2 == 0) {
		return false;
	}
	if (n_moves % 2 != 0 && sym % 2 != 0) {
		return false;
	}
	board[x][y] = sym;
	n_moves++;
	return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
	auto check_line = [](int a, int b, int c) {
		return (a != 0 && b != 0 && c != 0) && (a + b + c == 15);
		};

	for (int i = 0; i < 3; ++i) {
		if (check_line(board[i][0], board[i][1], board[i][2]) ||
			check_line(board[0][i], board[1][i], board[2][i])) {
			return true;
		}
	}

	return check_line(board[0][0], board[1][1], board[2][2]) ||
		check_line(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
	return n_moves == 9 && !is_win(player);
}


bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK) {
		return false;
	}

	board[x][y] = BLANK;
	--n_moves;
	return true;
}



//  NumericalUI Class Implementation

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {}


std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
	std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

	for (int i = 0; i < 2; ++i) {
		int beginning = (i == 0) ? 1 : 2;
		std::string label = (beginning == 1) ? "Player 1 (Odd: 1,3,5,7,9)" : "Player 2 (Even: 2,4,6,8)";

		display_message("=== Setup " + label + " ===");
		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(name);

		if (type == bgf::PlayerType::RANDOM) {
			players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, beginning);
		}
		else {
			players[i] = std::make_shared<bgf::Player<int>>(name, beginning, type);
		}
	}

	return players;
}

std::optional<bgf::Move<int>>NumericalUI::get_human_move(const bgf::Player<int>& player) {
	int x, y, symbol;

	if (player.get_symbol() % 2 != 0) {
		std::cout << player.get_name() << "'s turn. Enter row (0-2), column (0-2), and odd number (1,3,5,7,9): ";

	}

	else {
		std::cout << player.get_name() << "'s turn. Enter row (0-2), column (0-2), and even number (2,4,6,8): ";
	}

	if (!(std::cin >> x >> y >> symbol)) {
		std::cin.clear();
		std::cin.ignore(1000, '\n');
		return std::nullopt;
	}
	return bgf::Move<int>(x, y, symbol);
}
	