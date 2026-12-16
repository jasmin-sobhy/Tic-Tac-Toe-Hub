#include "PyramidTicTacToe_Game.h"
#include <iostream>

PyramidBoard::PyramidBoard() : Board<char>(3, 5, '#') {
    board[0][2] = ' ';
    board[1][1] = ' '; board[1][2] = ' '; board[1][3] = ' ';
    for (int j = 0; j < 5; j++) {
        board[2][j] = ' ';
    }
}

bool PyramidBoard::is_valid_cell(int x, int y) const {
    if (!in_bounds(x, y)) return false;
    if (x == 0 && y == 2) return true;
    if (x == 1 && y >= 1 && y <= 3) return true;
    if (x == 2 && y >= 0 && y <= 4) return true;
    return false;
}

bool PyramidBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_valid_cell(x, y) || board[x][y] != ' ') {
        return false;
    }

    board[x][y] = sym;
    n_moves++;
    return true;
}

bool PyramidBoard::is_win(const Player<char>& player) const {
    char s = player.get_symbol();

    if (board[1][1] == s && board[1][2] == s && board[1][3] == s) return true;

    if (board[2][0] == s && board[2][1] == s && board[2][2] == s) return true;
    if (board[2][1] == s && board[2][2] == s && board[2][3] == s) return true;
    if (board[2][2] == s && board[2][3] == s && board[2][4] == s) return true;

    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    if (board[0][2] == s && board[1][3] == s && board[2][4] == s) return true;

    return false;
}

bool PyramidBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5; j++) {
            if (is_valid_cell(i, j) && board[i][j] == ' ') {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

PyramidConsoleUI::PyramidConsoleUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> PyramidConsoleUI::setup_players() {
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

optional<Move<char>> PyramidConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row (0-2) and col (0-4): ";
    cin >> x >> y;
    return Move<char>(x, y, player.get_symbol());
}
