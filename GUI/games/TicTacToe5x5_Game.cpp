#include "TicTacToe5x5_Game.h"
 
//===================================== XOBoard ========================================

TicTacToe5x5_Board::TicTacToe5x5_Board() : bgf::Board<char>(Board_Size, Board_Size, space) {}

int TicTacToe5x5_Board::CountThree_inRow(char symbol) const {
      int count = 0;

    const int Last_Start = Board_Size - Row_Sequence;

    for (int i = 0; i < Board_Size; i++) {
        for (int j = 0; j <= Last_Start; j++) {
            //Horizontally

            if (board[i][j] == symbol &&
                board[i][j + 1] == symbol &&
                board[i][j + 2] == symbol)
                count++;

            //vertically

            if (board[j][i] == symbol &&
                board[j + 1][i] == symbol &&
                board[j + 2][i] == symbol)
                count++;
        }
    }

    for (int i = 0; i <= Last_Start; i++) {
        for (int j = 0; j <= Last_Start; j++) {

            //Main Diagonal
            if (board[i][j] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j + 2] == symbol)
                count++;
            //Reverse Diagonal
            if (board[i][j + 2] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j] == symbol)
                count++;
        }
    }

    return count;
}

bool TicTacToe5x5_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != space)
        return false;

    board[x][y] = move.get_symbol();
    n_moves++;

    return true;
}

bool TicTacToe5x5_Board::is_win(const bgf::Player<char>& player) const {

    if (n_moves < Max_Moves)
        return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    int playerCount = CountThree_inRow(symbol);
    int opponentCount = CountThree_inRow(opponent);

    return playerCount > opponentCount;
}

bool TicTacToe5x5_Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < Max_Moves)
        return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    int playerCount = CountThree_inRow(symbol);
    int opponentCount = CountThree_inRow(opponent);

    return playerCount == opponentCount;
}

bool TicTacToe5x5_Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < Max_Moves)
        return false;

    char symbol = player.get_symbol();
    char opponent = (symbol == 'X') ? 'O' : 'X';

    int playerCount = CountThree_inRow(symbol);
    int opponentCount = CountThree_inRow(opponent);

    return playerCount < opponentCount;
}

bool TicTacToe5x5_Board::undo_move(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == space) {
        return false;
    }

    board[x][y] = space;
    n_moves--;
    return true;
}
std::unique_ptr<bgf::Board<char>> TicTacToe5x5_Board::clone() const {
    return std::make_unique<TicTacToe5x5_Board>(*this);
}
std::vector<bgf::Move<char>> TicTacToe5x5_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (n_moves >= Max_Moves)
        return moves;

    moves.reserve(Board_Size * Board_Size - n_moves);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == space) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
// ==================== XOMinimaxPlayer ==============================
TicTacToe5x5_AIPlayer::TicTacToe5x5_AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char TicTacToe5x5_AIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int TicTacToe5x5_AIPlayer::minimax(TicTacToe5x5_Board& sim, int depth, int alpha, int beta, bool is_maximizing) const {
    char current = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim.get_valid_moves(current);

    if (moves.empty() || depth == Max_Depth) {
        return sim.CountThree_inRow(symbol) - sim.CountThree_inRow(opponent_symbol());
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
std::optional<bgf::Move<char>> TicTacToe5x5_AIPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> copy = real_board->clone();
    TicTacToe5x5_Board* sim = dynamic_cast<TicTacToe5x5_Board*>(copy.get());
    if (!sim) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) {
        return std::nullopt;
    }

    bgf::Move<char> best_move = candidates[0];
    int best_score = std::numeric_limits<int>::min();

    for (const auto& move : candidates) {
        sim->update_board(move);
        int score = minimax(*sim, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}


// ========================= XOConsoleUI =============================
TicTacToe5x5_UI::TicTacToe5x5_UI() : bgf::ConsoleUI<char>(3) {}

void TicTacToe5x5_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    int rows = 5;
    int columns = 5;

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

std::array<std::shared_ptr<bgf::Player<char>>, 2> TicTacToe5x5_UI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<TicTacToe5x5_AIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> TicTacToe5x5_UI::get_human_move(const bgf::Player<char>& player) {
    const int last = 4;
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to " << last << "): ";

    while (!(std::cin >> x >> y) || x < 0 || x > last || y < 0 || y > last) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and " << last << ": ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}