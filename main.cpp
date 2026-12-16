#include <iostream>
#include <limits>
#include <memory>

#include "Game #12/Ultimate_XO.cpp"
#include "Game #3_5x5 TicTacToe/TicTacToe5x5_Game.h"
#include "Game #4_Word TicTacToe/Word_Tic_Tac_Toe_Game.h"
#include "Game #7_Kamel/FourByFour_game.h"
#include "Kamel #7-#8-#9/Game #8/Pyramid_Game.h"
#include "Game #9/Numerical_Game.h"
#include "Game #5_Misere TicTacToe/Misere_TicTacToe.h"
#include "Game #6_Diamond TicTacToe/Diamond_TicTacToe.h"
#include "Marcel #1-#2/#1/SUS_game.h"
#include "Marcel #1-#2/#2/FourInARow_game.h"

void play_ultimate_xo()
{
    int rule = 1;
    std::cout << "\nUltimate XO: 1) forced board  2) free board choice: ";
    while (!(std::cin >> rule) || (rule != 1 && rule != 2))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Choose 1 or 2: ";
    }
    auto ui = std::make_shared<UltimateXOConsoleUI>();
    auto board = std::make_shared<UltimateXO>(rule == 2);
    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}
void play_numerical()
{
    auto ui = std::make_shared<NumericalUI>();
    auto b = std::make_shared<NumericalBoard>();
    bgf::GameEngine<int> g(b, ui->setup_players(), ui);
    g.run();
}
void play_5x5()
{
    auto ui = std::make_shared<TicTacToe5x5_UI>();
    auto b = std::make_shared<TicTacToe5x5_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_word()
{
    auto ui = std::make_shared<Word_Tic_Tac_Toe_UI>();
    auto b = std::make_shared<Word_Tic_Tac_Toe_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_4x4()
{
    auto ui = std::make_shared<FourByFour_UI>(3);
    auto b = std::make_shared<FourByFour_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_pyramid()
{
    auto ui = std::make_shared<Pyramid_UI>();
    auto b = std::make_shared<Pyramid_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_misere()
{
    auto ui = std::make_shared<MisereTicTacToeUI>();
    auto b = std::make_shared<MisereTicTacToeBoard>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_diamond()
{
    auto ui = std::make_shared<DiamondTicTacToeUI>();
    auto b = std::make_shared<DiamondTicTacToeBoard>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_sus()
{
    auto ui = std::make_shared<SUS_UI>();
    auto b = std::make_shared<SUS_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}
void play_fourinarow()
{
    auto ui = std::make_shared<FourInARow_UI>();
    auto b = std::make_shared<FourInARow_Board>();
    bgf::GameEngine<char> g(b, ui->setup_players(), ui);
    g.run();
}

int main()
{
    while (true)
    {
        std::cout << "\nBoard games\n1. Ultimate XO\n2. 5x5 Tic-Tac-Toe\n3. Word Tic-Tac-Toe\n4. 4x4 Tic-Tac-Toe\n5. Misere Tic-Tac-Toe\n6. Diamond Tic-Tac-Toe\n7. Pyramid Tic-Tac-Toe\n8. SUS\n9. Four in a Row\n10. Numerical Game\n0. Exit\nChoose a game: ";
        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        switch (choice)
        {
        case 1:
            play_ultimate_xo();
            break;
        case 2:
            play_5x5();
            break;
        case 3:
            play_word();
            break;
        case 4:
            play_4x4();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_pyramid();
            break;
        case 8:
            play_sus();
            break;
        case 9:
            play_fourinarow();
            break;
        case 10:
            play_numerical();
            break;
        case 0:
            return 0;
        default:
            std::cout << "Invalid choice.\n";
        }
    }
}
