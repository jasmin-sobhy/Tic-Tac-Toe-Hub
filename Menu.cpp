#include <iostream>
#include <limits>
#include <memory>
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "TicTacToe5x5_Game.h"
#include "WordTicTacToe_Game.h"
#include "MisereTicTacToe_Game.h"
#include "DiamondTicTacToe_Game.h"
#include "TicTacToe4x4_Game.h"
#include "PyramidTicTacToe_Game.h"
#include "NumericalTicTacToe_Game.h"
#include "InfinityTicTacToe_Game.h"
#include "MemoryTicTacToe_Game.h"

using namespace std;
using namespace bgf;

void playXO() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playSUS() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playFourInARow() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void play5x5() {
    auto ui = make_shared<TicTacToe5x5ConsoleUI>();
    auto board = make_shared<TicTacToe5x5Board>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playWordXO() {
    auto ui = make_shared<WordTicTacToeConsoleUI>();
    auto board = make_shared<WordTicTacToeBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playMisere() {
    auto ui = make_shared<MisereConsoleUI>();
    auto board = make_shared<MisereBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playDiamond() {
    auto ui = make_shared<DiamondConsoleUI>();
    auto board = make_shared<DiamondBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void play4x4() {
    auto ui = make_shared<TicTacToe4x4ConsoleUI>();
    auto board = make_shared<TicTacToe4x4Board>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playPyramid() {
    auto ui = make_shared<PyramidConsoleUI>();
    auto board = make_shared<PyramidBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playNumerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();
    GameEngine<int> game(board, players, ui);
    game.run();
}

void playInfinity() {
    auto ui = make_shared<InfinityConsoleUI>();
    auto board = make_shared<InfinityBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void playMemory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    int choice;

    while (true) {
        cout << "\n========================================\n";
        cout << "       FCAI Board Games Menu\n";
        cout << "========================================\n";
        cout << "0. Classic X-O (3x3)\n";
        cout << "1. SUS\n";
        cout << "2. Four-in-a-row\n";
        cout << "3. 5x5 Tic-Tac-Toe\n";
        cout << "4. Word Tic-Tac-Toe\n";
        cout << "5. Misere Tic-Tac-Toe\n";
        cout << "6. Diamond Tic-Tac-Toe\n";
        cout << "7. 4x4 Tic-Tac-Toe\n";
        cout << "8. Pyramid Tic-Tac-Toe\n";
        cout << "9. Numerical Tic-Tac-Toe\n";
        cout << "10. Infinity Tic-Tac-Toe\n";
        cout << "11. Memory Tic-Tac-Toe\n";
        cout << "12. Exit\n";
        cout << "========================================\n";
        cout << "Choose a game: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Try again.\n";
            continue;
        }

        if (choice == 12) {
            break;
        }

        switch (choice) {
            case 0:
                cout << "the game (Classic X-O) is running\n";
                playXO();
                break;
            case 1:
                cout << "the game (SUS) is running\n";
                playSUS();
                break;
            case 2:
                cout << "the game (Four-in-a-row) is running\n";
                playFourInARow();
                break;
            case 3:
                cout << "the game (5x5 Tic-Tac-Toe) is running\n";
                play5x5();
                break;
            case 4:
                cout << "the game (Word Tic-Tac-Toe) is running\n";
                playWordXO();
                break;
            case 5:
                cout << "the game (Misere Tic-Tac-Toe) is running\n";
                playMisere();
                break;
            case 6:
                cout << "the game (Diamond Tic-Tac-Toe) is running\n";
                playDiamond();
                break;
            case 7:
                cout << "the game (4x4 Tic-Tac-Toe) is running\n";
                play4x4();
                break;
            case 8:
                cout << "the game (Pyramid Tic-Tac-Toe) is running\n";
                playPyramid();
                break;
            case 9:
                cout << "the game (Numerical Tic-Tac-Toe) is running\n";
                playNumerical();
                break;
            case 10:
                cout << "the game (Infinity Tic-Tac-Toe) is running\n";
                playInfinity();
                break;
            case 11:
                cout << "the game (Memory Tic-Tac-Toe) is running\n";
                playMemory();
                break;
            default:
                cout << "Invalid choice. Try again.\n";
                break;
        }
    }

    return 0;
}