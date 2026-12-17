#include "Memory_Tic_Tac_Toe.h"
#include<algorithm>
#include<iostream>

Memory_Tic_Tac_Toe_Board::Memory_Tic_Tac_Toe_Board()
    : bgf::Board<char>(Board_Size, Board_Size, space) {}

bool Memory_Tic_Tac_Toe_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != space)
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    board[x][y] = symbol;
    n_moves++;

    return true;
}
bool Memory_Tic_Tac_Toe_Board::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int i = 0; i < Board_Size; i++) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) {
            return true;
        }
        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol) {
            return true;
        }
    }
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) {
        return true;
    }
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) {
        return true;
    }
    return false;
}
bool Memory_Tic_Tac_Toe_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == Max_Moves && !is_win(player);
}
bool Memory_Tic_Tac_Toe_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == space) {
        return false;
    }

    board[x][y] = space;
    n_moves--;
    return true;
}
std::unique_ptr<bgf::Board<char>> Memory_Tic_Tac_Toe_Board::clone() const {
    return std::make_unique<Memory_Tic_Tac_Toe_Board>(*this);
}
std::vector<bgf::Move<char>> Memory_Tic_Tac_Toe_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (n_moves >= Max_Moves)
        return moves;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == space) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
std::vector<std::vector<char>> Memory_Tic_Tac_Toe_Board::get_display_matrix() const {
    std::vector<std::vector<char>> matrix = board;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (matrix[i][j] != space) {
                matrix[i][j] = hidden;
            }
        }
    }
    return matrix;
}
Memory_Tic_Tac_Toe_AIPlayer::Memory_Tic_Tac_Toe_AIPlayer(std::string name, char symbol)
    :bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
    opponent("Opponent", symbol == 'X' ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

int Memory_Tic_Tac_Toe_AIPlayer::minimax(Memory_Tic_Tac_Toe_Board& sim, int depth, int alpha, int beta, bool is_maximizing)const {
    if (sim.is_win(*this)) {
        return 10 - depth;
    }
    if (sim.is_win(opponent)) {
        return depth - 10;
    }

    char current_symbol = is_maximizing ? get_symbol() : opponent.get_symbol();
    std::vector<bgf::Move<char>> moves = sim.get_valid_moves(current_symbol);

    if (moves.empty()) {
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
std::optional<bgf::Move<char>> Memory_Tic_Tac_Toe_AIPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = real_board->clone();
    Memory_Tic_Tac_Toe_Board* sim = dynamic_cast<Memory_Tic_Tac_Toe_Board*>(copy.get());
    if (!sim)
        return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(get_symbol());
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

Memory_Tic_Tac_Toe_UI::Memory_Tic_Tac_Toe_UI() :bgf::ConsoleUI<char>(3) {}

void Memory_Tic_Tac_Toe_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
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

std::array<std::shared_ptr<bgf::Player<char>>, 2> Memory_Tic_Tac_Toe_UI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<Memory_Tic_Tac_Toe_AIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}
std::optional<bgf::Move<char>> Memory_Tic_Tac_Toe_UI::get_human_move(const bgf::Player<char>& player) {
    const int last = 2;
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << ") enter row and column (0 to " << last << "): ";

    while (!(std::cin >> x >> y) || x < 0 || x > last || y < 0 || y > last) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row and column (0 to " << last << "): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

