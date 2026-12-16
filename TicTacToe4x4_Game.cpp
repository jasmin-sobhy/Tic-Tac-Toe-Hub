#include "TicTacToe4x4_Game.h"
#include <iostream>
#include <cmath>

TicTacToe4x4Board::TicTacToe4x4Board() : Board<char>(4, 4, ' ') {
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool TicTacToe4x4Board::update_board(const Move<char>& move) {
    if (!move.has_origin()) return false;

    int x1 = move.get_from_x().value();
    int y1 = move.get_from_y().value();
    int x2 = move.get_x();
    int y2 = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x1, y1) || !in_bounds(x2, y2)) return false;
    if (board[x1][y1] != sym || board[x2][y2] != ' ') return false;

    if (abs(x2 - x1) + abs(y2 - y1) != 1) return false;

    board[x1][y1] = ' ';
    board[x2][y2] = sym;
    n_moves++;
    return true;
}

bool TicTacToe4x4Board::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 2; j++) {
            if (board[i][j] == s && board[i][j + 1] == s && board[i][j + 2] == s)
                return true;
            if (board[j][i] == s && board[j + 1][i] == s && board[j + 2][i] == s)
                return true;
        }
    }

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            if (board[i][j] == s && board[i + 1][j + 1] == s && board[i + 2][j + 2] == s)
                return true;
            if (board[i][j + 2] == s && board[i + 1][j + 1] == s && board[i + 2][j] == s)
                return true;
        }
    }

    return false;
}

bool TicTacToe4x4Board::is_draw(const Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() && !is_win(player);
}

vector<Move<char>> TicTacToe4x4Board::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (board[i][j] == symbol) {
                if (in_bounds(i - 1, j) && board[i - 1][j] == ' ') moves.push_back(Move<char>(i - 1, j, symbol, i, j));
                if (in_bounds(i + 1, j) && board[i + 1][j] == ' ') moves.push_back(Move<char>(i + 1, j, symbol, i, j));
                if (in_bounds(i, j - 1) && board[i][j - 1] == ' ') moves.push_back(Move<char>(i, j - 1, symbol, i, j));
                if (in_bounds(i, j + 1) && board[i][j + 1] == ' ') moves.push_back(Move<char>(i, j + 1, symbol, i, j));
            }
        }
    }
    return moves;
}

TicTacToe4x4ConsoleUI::TicTacToe4x4ConsoleUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> TicTacToe4x4ConsoleUI::setup_players() {
    string name1 = prompt_player_name("Player X");
    PlayerType type1 = prompt_player_type("Player X");
    shared_ptr<Player<char>> p1;
    if (type1 == PlayerType::RANDOM) p1 = make_shared<RandomPlayer<char>>(name1, 'X');
    else p1 = make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);

    string name2 = prompt_player_name("Player O");
    PlayerType type2 = prompt_player_type("Player O");
    shared_ptr<Player<char>> p2;
    if (type2 == PlayerType::RANDOM) p2 = make_shared<RandomPlayer<char>>(name2, 'O');
    else p2 = make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);

    return {p1, p2};
}

optional<Move<char>> TicTacToe4x4ConsoleUI::get_human_move(const Player<char>& player) {
    int x1, y1, x2, y2;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter from (x y) and to (x y): ";
    cin >> x1 >> y1 >> x2 >> y2;
    return Move<char>(x2, y2, player.get_symbol(), x1, y1);
}
