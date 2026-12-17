#include "Word_Tic_Tac_Toe.h"
#include<fstream>
#include<iostream>
#include <cctype>

//===================================== Word_Board ========================================
Word_Tic_Tac_Toe_Board::Word_Tic_Tac_Toe_Board()
    : bgf::Board<char>(Board_Size, Board_Size, space)
{
    std::ifstream file("dic.txt");
    if (!file.is_open()) {
        std::cerr << "Error: cannot open dic.txt\n";
        return;
    }

    std::string word;
    while (file >> word) {
        for (char& c : word) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        words.insert(word);
    }
}


bool Word_Tic_Tac_Toe_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != space)
        return false;

    char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (ch < 'A' || ch > 'Z')
        return false;

    board[x][y] = ch;
    n_moves++;

    return true;
}
bool Word_Tic_Tac_Toe_Board::is_win(const bgf::Player<char>& player) const {
    const int Last_Start = Board_Size - Row_Sequence;
    for (int i = 0; i < Board_Size; i++) {
        for (int j = 0; j < Board_Size; j++) {

            if (j <= Last_Start && board[i][j] != space && board[i][j + 1] != space && board[i][j + 2] != space) {
                std::string letter = { board[i][j],board[i][j + 1],board[i][j + 2] };
                std::string rev(letter.rbegin(), letter.rend());
                if (words.count(letter) > 0 || words.count(rev) > 0) {
                    return true;
                }
            }
            if (i <= Last_Start && board[i][j] != space && board[i + 1][j] != space && board[i + 2][j] != space) {
                std::string letter = { board[i][j],board[i + 1][j],board[i + 2][j] };
                std::string rev(letter.rbegin(), letter.rend());
                if (words.count(letter) > 0 || words.count(rev) > 0) {
                    return true;
                }
            }
            if (i <= Last_Start && j <= Last_Start && board[i][j] != space && board[i + 1][j + 1] != space && board[i + 2][j + 2] != space) {
                std::string letter{ board[i][j],board[i + 1][j + 1],board[i + 2][j + 2] };
                std::string rev(letter.rbegin(), letter.rend());
                if (words.count(letter) > 0 || words.count(rev) > 0) {
                    return true;
                }
            }
            if (i <= Last_Start && j <= Last_Start && board[i][j + 2] != space && board[i + 1][j + 1] != space && board[i + 2][j] != space) {
                std::string letter{ board[i][j + 2],board[i + 1][j + 1],board[i + 2][j] };
                std::string rev(letter.rbegin(), letter.rend());

                if (words.count(letter) > 0 || words.count(rev) > 0) {
                    return true;
                }
            }
        }
    }
    return false;
}
bool Word_Tic_Tac_Toe_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == Max_Moves && !is_win(player);
}
bool Word_Tic_Tac_Toe_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == space) {
        return false;
    }

    board[x][y] = space;
    n_moves--;
    return true;
}
std::unique_ptr<bgf::Board<char>> Word_Tic_Tac_Toe_Board::clone() const {
    return std::make_unique<Word_Tic_Tac_Toe_Board>(*this);
}
std::vector<bgf::Move<char>> Word_Tic_Tac_Toe_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (n_moves >= Max_Moves)
        return moves;

    moves.reserve((Board_Size * Board_Size - n_moves) * 26);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == space) {
                for (char ch = 'A'; ch <= 'Z'; ch++) {
                    moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return moves;
}
// ============================== Word_AIPlayer =========================================
Word_Tic_Tac_Toe_AIPlayer::Word_Tic_Tac_Toe_AIPlayer(std::string name)
    :bgf::Player<char>(name, '-', bgf::PlayerType::AI) {}
int Word_Tic_Tac_Toe_AIPlayer::minimax(Word_Tic_Tac_Toe_Board& sim, int depth, int alpha, int beta, bool is_maximizing)const {
    if (sim.is_win(*this)) {
        return is_maximizing ? -(10 - depth) : (10 - depth);
    }

    std::vector<bgf::Move<char>> moves = sim.get_valid_moves('A');

    if (moves.empty() || depth == Max_Depth) {
        return 0;
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim.update_board(move);
            best = std::max(best, minimax(sim, depth + 1, alpha, beta, false));
            sim.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim.update_board(move);
            best = std::min(best, minimax(sim, depth + 1, alpha, beta, true));
            sim.undo_move(move);

            beta = std::min(beta, best);
            if (beta <= alpha) {
                break;
            }
        }
        return best;
    }
}
std::optional<bgf::Move<char>> Word_Tic_Tac_Toe_AIPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = real_board->clone();
    Word_Tic_Tac_Toe_Board* sim = dynamic_cast<Word_Tic_Tac_Toe_Board*>(copy.get());
    if (!sim)
        return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves('A');
    if (moves.empty())
        return std::nullopt;

    bgf::Move<char> best_move = moves[0];
    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    constexpr int beta = std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim->update_board(move);
        int score = minimax(*sim, 1, alpha, beta, false);
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

// ============================== Word_ConsoleUI =========================================
Word_Tic_Tac_Toe_UI::Word_Tic_Tac_Toe_UI() :bgf::ConsoleUI<char>(3) {}

void Word_Tic_Tac_Toe_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    int rows = 3;
    int columns = 3;

    std::cout << "\n    ";
    for (int j = 0; j < columns; j++) {
        std::cout << " " << j << "  ";
    }
    std::cout << "\n";

    for (int i = 0; i < rows; i++) {
        std::cout << "   " << std::string(columns * 4 + 1, '-') << "\n";

        std::cout << " " << i << " |";
        for (int j = 0; j < columns; j++) {
            std::cout << " " << matrix[i][j] << " |";
        }
        std::cout << "\n";
    }
    std::cout << "   " << std::string(columns * 4 + 1, '-') << "\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Word_Tic_Tac_Toe_UI::setup_players() {
    const char placeholder = '-';
    auto create_player = [this](const std::string& label, char placeholder)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, placeholder);
        case bgf::PlayerType::AI:
            return std::make_shared<Word_Tic_Tac_Toe_AIPlayer>(name);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, placeholder, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", placeholder),
        create_player("Player 2",placeholder)
    };
}
std::optional<bgf::Move<char>> Word_Tic_Tac_Toe_UI::get_human_move(const bgf::Player<char>& player) {
    const int last = 2;
    int x, y;
    char letter;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << ", enter row, column (0 to " << last << ") and a letter: ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > last || y < 0 || y > last) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, column (0 to " << last << ") and a letter: ";
    }

    return bgf::Move<char>(x, y, letter);
}
