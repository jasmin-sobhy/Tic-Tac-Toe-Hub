#include "TicTacToe5x5_Game.h"

#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;

// ================= Board =================

TicTacToe5x5Board::TicTacToe5x5Board() : Board<char>(5, 5, BLANK) {
}

bool TicTacToe5x5Board::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (n_moves >= MAX_MOVES) return false;          // game is finished
    if (!in_bounds(x, y)) return false;
    if (symbol != 'X' && symbol != 'O') return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool TicTacToe5x5Board::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

int TicTacToe5x5Board::count_sequences(const vector<vector<char>>& matrix, char symbol) {
    int count = 0;

    // check every row (3 places in each row)
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 3; j++) {
            if (matrix[i][j] == symbol && matrix[i][j + 1] == symbol && matrix[i][j + 2] == symbol)
                count++;
        }
    }

    // check every column
    for (int j = 0; j < 5; j++) {
        for (int i = 0; i < 3; i++) {
            if (matrix[i][j] == symbol && matrix[i + 1][j] == symbol && matrix[i + 2][j] == symbol)
                count++;
        }
    }

    // check diagonals (top-left to bottom-right)
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (matrix[i][j] == symbol && matrix[i + 1][j + 1] == symbol && matrix[i + 2][j + 2] == symbol)
                count++;
        }
    }

    // check diagonals (top-right to bottom-left)
    for (int i = 0; i < 3; i++) {
        for (int j = 2; j < 5; j++) {
            if (matrix[i][j] == symbol && matrix[i + 1][j - 1] == symbol && matrix[i + 2][j - 2] == symbol)
                count++;
        }
    }

    return count;
}

bool TicTacToe5x5Board::is_win(const Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char mine = player.get_symbol();
    char other = 'X';
    if (mine == 'X') other = 'O';

    return count_sequences(board, mine) > count_sequences(board, other);
}

bool TicTacToe5x5Board::is_lose(const Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char mine = player.get_symbol();
    char other = 'X';
    if (mine == 'X') other = 'O';

    return count_sequences(board, mine) < count_sequences(board, other);
}

bool TicTacToe5x5Board::is_draw(const Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char mine = player.get_symbol();
    char other = 'X';
    if (mine == 'X') other = 'O';

    return count_sequences(board, mine) == count_sequences(board, other);
}

unique_ptr<Board<char>> TicTacToe5x5Board::clone() const {
    return make_unique<TicTacToe5x5Board>(*this);
}

vector<Move<char>> TicTacToe5x5Board::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    if (n_moves >= MAX_MOVES) return moves;

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ================= Smart AI (Minimax) =================

TicTacToe5x5MinimaxPlayer::TicTacToe5x5MinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {
}

char TicTacToe5x5MinimaxPlayer::opponent_symbol() const {
    if (symbol == 'X') return 'O';
    return 'X';
}

// my sequences - opponent sequences
int TicTacToe5x5MinimaxPlayer::evaluate(const Board<char>& sim_board) const {
    int mine = TicTacToe5x5Board::count_sequences(sim_board.get_board_matrix(), symbol);
    int other = TicTacToe5x5Board::count_sequences(sim_board.get_board_matrix(), opponent_symbol());
    return mine - other;
}
// recursive function: tries the moves, then undoes them (backtracking)
int TicTacToe5x5MinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool my_turn) const {
    if (depth == 0) return evaluate(sim_board);

    char current = opponent_symbol();
    if (my_turn) current = symbol;

    vector<Move<char>> moves = sim_board.get_valid_moves(current);
    if (moves.empty()) return evaluate(sim_board);

    int best;
    if (my_turn) best = -1000;
    else best = 1000;

    for (int i = 0; i < moves.size(); i++) {
        sim_board.update_board(moves[i]);
        int score = minimax(sim_board, depth - 1, !my_turn);
        sim_board.undo_move(moves[i]);

        if (my_turn && score > best) best = score;
        if (!my_turn && score < best) best = score;
    }
    return best;
}

optional<Move<char>> TicTacToe5x5MinimaxPlayer::choose_move() {
    if (get_board_ptr() == nullptr) return nullopt;

    // copy of the board, so the real board is not changed
    unique_ptr<Board<char>> sim_board = get_board_ptr()->clone();

    vector<Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    // look 3 moves ahead, and in the end of the game look until the end
    int remaining = 24 - sim_board->get_n_moves();
    int depth = 3;
    if (remaining <= 8) depth = remaining;

    int best_score = -1000;
    int best_index = 0;

    for (int i = 0; i < moves.size(); i++) {
        sim_board->update_board(moves[i]);
        int score = minimax(*sim_board, depth - 1, false);
        sim_board->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_index = i;
        }
    }
    return moves[best_index];
}

// ================= Console UI =================

TicTacToe5x5ConsoleUI::TicTacToe5x5ConsoleUI() : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> TicTacToe5x5ConsoleUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    string labels[2] = { "Player X", "Player O" };

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(labels[i]);
        PlayerType type = prompt_player_type(labels[i]);

        if (type == PlayerType::RANDOM) {
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
        }
        else if (type == PlayerType::AI) {
            players[i] = make_shared<TicTacToe5x5MinimaxPlayer>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
        }
    }
    return players;
}

optional<Move<char>> TicTacToe5x5ConsoleUI::get_human_move(const Player<char>& player) {
    int row, column;

    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 4): ";

    while (!(cin >> row >> column) ||
        row < 0 || row > 4 || column < 0 || column > 4) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }

    return Move<char>(row, column, player.get_symbol());
}