#include "MemoryTicTacToe_Game.h"

#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;

MemoryTicTacToeBoard::MemoryTicTacToeBoard() : Board<char>(3, 3, BLANK) {
}

bool MemoryTicTacToeBoard::update_board(const Move<char>& move) {
    int row = move.get_x();
    int column = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, column)) return false;
    if (symbol != 'X' && symbol != 'O') return false;
    if (board[row][column] != BLANK) return false;

    board[row][column] = symbol;
    n_moves++;
    return true;
}

bool MemoryTicTacToeBoard::has_three(char symbol) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol)
            return true;

        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)
            return true;
    }

    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol)
        return true;

    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol)
        return true;

    return false;
}

bool MemoryTicTacToeBoard::is_win(const Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool MemoryTicTacToeBoard::is_draw(const Player<char>&) const {
    return n_moves == 9;
}

vector<vector<char>> MemoryTicTacToeBoard::get_display_matrix() const {
    return vector<vector<char>>(3, vector<char>(3, BLANK));
}

vector<Move<char>> MemoryTicTacToeBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            if (board[row][column] == BLANK) {
                moves.push_back(Move<char>(row, column, symbol));
            }
        }
    }

    return moves;
}

MemoryTicTacToeConsoleUI::MemoryTicTacToeConsoleUI() : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> MemoryTicTacToeConsoleUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    string labels[2] = { "Player X", "Player O" };

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(labels[i]);

        cout << "Choose " << labels[i] << " type:\n";
        cout << "1. Human\n";
        cout << "2. Random Computer\n";
        cout << "> ";

        int choice;
        while (!(cin >> choice) || choice < 1 || choice > 2) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2) {
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
        }
    }

    return players;
}

optional<Move<char>> MemoryTicTacToeConsoleUI::get_human_move(const Player<char>& player) {
    int row, column;

    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), choose an empty cell. Enter row and column (0 to 2): ";

    while (!(cin >> row >> column) || row < 0 || row > 2 || column < 0 || column > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return Move<char>(row, column, player.get_symbol());
}
