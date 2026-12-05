#include "../BoardGame_Framework.h"
#include "XO.cpp"

using std::string;

class UltimateXO : public bgf::Board<char>
{
private:
    inline static char empty = ' ';
    inline static char drawn = 'D';

    XO small_boards[3][3];
    int next_board_x = -1;
    int next_board_y = -1;
    bool free_board_choice;

    bool BoardIsClosed(int x, int y) const {
        char state = board[y][x];
        return state == 'X' || state == 'O' || state == drawn;
    }

    void UpdateBoardState(int x, int y) {
        bgf::Player<char> x_player("X", 'X', bgf::PlayerType::HUMAN);
        bgf::Player<char> o_player("O", 'O', bgf::PlayerType::HUMAN);

        if (small_boards[y][x].is_win(x_player))
            board[y][x] = 'X';
        else if (small_boards[y][x].is_win(o_player))
            board[y][x] = 'O';
        else if (small_boards[y][x].is_draw(x_player))
            board[y][x] = drawn;
    }

    bool OuterWin(char symbol) const {
        for (int i = 0; i < 3; i++) {
            if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
                (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol))
                return true;
        }

        return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
               (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
    }

public:
    UltimateXO(bool free_board_choice = false)
        : bgf::Board<char>(3, 3, empty), free_board_choice(free_board_choice) {}

    // Move coordinates: cell x/y, with small-board x/y in origin.
    bool update_board(const bgf::Move<char>& move) override {
        auto origin_x = move.get_from_x();
        auto origin_y = move.get_from_y();
        if (!origin_x || !origin_y) return false;

        int board_x = *origin_x;
        int board_y = *origin_y;
        int cell_x = move.get_x();
        int cell_y = move.get_y();

        if (board_x < 0 || board_x > 2 || board_y < 0 || board_y > 2 ||
            cell_x < 0 || cell_x > 2 || cell_y < 0 || cell_y > 2)
            return false;

        bool was_forced = !free_board_choice && next_board_x != -1 &&
                          !BoardIsClosed(next_board_x, next_board_y);

        if (was_forced &&
            (board_x != next_board_x || board_y != next_board_y))
            return false;

        if (BoardIsClosed(board_x, board_y)) return false;

        bgf::Move<char> cell_move(cell_x, cell_y, move.get_symbol());
        if (!small_boards[board_y][board_x].update_board(cell_move)) return false;

        ++n_moves;
        UpdateBoardState(board_x, board_y);

        // One player picks a board; the next player must use it.
        // After that, the following player can pick any open board.
        if (free_board_choice || was_forced || BoardIsClosed(board_x, board_y)) {
            next_board_x = -1;
            next_board_y = -1;
        } else {
            next_board_x = board_x;
            next_board_y = board_y;
        }

        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return OuterWin(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        if (is_win(player)) return false;

        for (int y = 0; y < 3; y++) {
            for (int x = 0; x < 3; x++) {
                if (!BoardIsClosed(x, y)) return false;
            }
        }
        return true;
    }

    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<UltimateXO>(*this);
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;

        for (int board_y = 0; board_y < 3; board_y++) {
            for (int board_x = 0; board_x < 3; board_x++) {
                if (BoardIsClosed(board_x, board_y)) continue;

                if (!free_board_choice && next_board_x != -1 && !BoardIsClosed(next_board_x, next_board_y) &&
                    (board_x != next_board_x || board_y != next_board_y))
                    continue;

                for (const auto& cell_move : small_boards[board_y][board_x].get_valid_moves(symbol)) {
                    moves.emplace_back(cell_move.get_x(), cell_move.get_y(), symbol,
                                       board_x, board_y);
                }
            }
        }
        return moves;
    }

    string GetBoardDrawing() const {
        string s;

        for (int board_y = 0; board_y < 3; board_y++) {
            for (int cell_y = 0; cell_y < 3; cell_y++) {
                for (int board_x = 0; board_x < 3; board_x++) {
                    char state = board[board_y][board_x];
                    for (int cell_x = 0; cell_x < 3; cell_x++) {
                        if (state == 'X' || state == 'O')
                            s += string(" ") + state + " ";
                        else {
                            char cell = small_boards[board_y][board_x].get_cell(cell_y, cell_x);
                            if (cell == empty || state == drawn)
                                s += std::to_string((board_y * 3 + cell_y) * 9 + board_x * 3 + cell_x + 1);
                            else
                                s += string(" ") + cell;
                            s += ' ';
                        }
                    }
                    if (board_x < 2) s += "| ";
                }
                s += '\n';
            }
            if (board_y < 2) s += "---------------\n";
        }
        return s;
    }

    std::vector<std::vector<char>> get_display_matrix() const override {
        std::vector<std::vector<char>> display(9, std::vector<char>(9, empty));

        for (int board_y = 0; board_y < 3; board_y++) {
            for (int board_x = 0; board_x < 3; board_x++) {
                char state = board[board_y][board_x];
                for (int cell_y = 0; cell_y < 3; cell_y++) {
                    for (int cell_x = 0; cell_x < 3; cell_x++) {
                        if (state == 'X' || state == 'O')
                            display[board_y * 3 + cell_y][board_x * 3 + cell_x] =
                                (cell_y == 1 && cell_x == 1) ? state : empty;
                        else if (state == drawn)
                            display[board_y * 3 + cell_y][board_x * 3 + cell_x] = 'D';
                        else {
                            char cell = small_boards[board_y][board_x].GetCell(cell_y, cell_x);
                            display[board_y * 3 + cell_y][board_x * 3 + cell_x] =
                                cell == empty ? '-' : cell;
                        }
                    }
                }
            }
        }
        return display;
    }
};

class UltimateXOConsoleUI : public bgf::ConsoleUI<char>
{
public:
    UltimateXOConsoleUI() : bgf::ConsoleUI<char>(3) {}

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
        if (matrix.size() != 9 || matrix[0].size() != 9) return;
        std::cout << "\n";
        for (int row = 0; row < 9; row++) {
            if (row == 3 || row == 6)
                std::cout << "    " << std::string(29, '-') << '\n';

            std::cout << "    ";
            for (int board_x = 0; board_x < 3; board_x++) {
                bool is_draw = true;
                for (int cell_x = 0; cell_x < 3; cell_x++) {
                    if (matrix[row][board_x * 3 + cell_x] != 'D') is_draw = false;
                }

                if (is_draw) {
                    if (row % 3 == 1) std::cout << "   draw  ";
                    else std::cout << "         ";
                } else {
                    for (int cell_x = 0; cell_x < 3; cell_x++) {
                        char value = matrix[row][board_x * 3 + cell_x];
                        if (value == '-')
                            std::cout << std::setw(2) << (row * 9 + board_x * 3 + cell_x + 1) << ' ';
                        else if (value == 'X' || value == 'O')
                            std::cout << ' ' << value << ' ';
                        else
                            std::cout << "   ";
                    }
                }

                if (board_x < 2) std::cout << '|';
            }
            std::cout << '\n';
        }
        std::cout << std::endl;
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::string x_name = prompt_player_name("Player X");
        std::string o_name = prompt_player_name("Player O");

        return {
            std::make_shared<bgf::Player<char>>(x_name, 'X', bgf::PlayerType::HUMAN),
            std::make_shared<bgf::Player<char>>(o_name, 'O', bgf::PlayerType::HUMAN)
        };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int number;
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ")"
                  << ", enter a cell number: ";

        while (!(std::cin >> number) || number < 1 || number > 81) {
            if (std::cin.eof()) return std::nullopt;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Enter a number from 1 to 81: ";
        }

        int row = (number - 1) / 9;
        int column = (number - 1) % 9;

        int board_x = column / 3;
        int board_y = row / 3;
        int cell_x = column % 3;
        int cell_y = row % 3;

        return bgf::Move<char>(cell_x, cell_y, player.get_symbol(), board_x, board_y);
    }
};
