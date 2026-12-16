#include "WordTicTacToe_Game.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;

// ================= Board =================

WordTicTacToeBoard::WordTicTacToeBoard() : Board<char>(3, 3, BLANK) {
    load_dictionary();
}

// reads all the words from dic.txt
void WordTicTacToeBoard::load_dictionary() {
    ifstream file("dic.txt");
    if (!file.is_open()) {
        cout << "Could not open dic.txt\n";
        return;
    }

    string word;
    while (file >> word) {
        for (int i = 0; i < word.size(); i++) {
            word[i] = toupper(word[i]);        // make it upper case
        }
        if (word.size() == 3) {
            dictionary.insert(word);
        }
    }
}

bool WordTicTacToeBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = toupper(move.get_symbol());

    if (!in_bounds(x, y)) return false;
    if (letter < 'A' || letter > 'Z') return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = letter;
    n_moves++;
    return true;
}

bool WordTicTacToeBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

// takes 3 cells in a line and checks if they make a word (in both directions)
bool WordTicTacToeBoard::line_is_word(int start_x, int start_y, int step_x, int step_y) const {
    string word = "";

    for (int k = 0; k < 3; k++) {
        char c = board[start_x + k * step_x][start_y + k * step_y];
        if (c == BLANK) return false;
        word = word + c;
    }

    string reversed = "";
    reversed = reversed + word[2] + word[1] + word[0];

    if (dictionary.count(word) > 0) return true;
    if (dictionary.count(reversed) > 0) return true;
    return false;
}

bool WordTicTacToeBoard::has_word() const {
    for (int i = 0; i < 3; i++) {
        if (line_is_word(i, 0, 0, 1)) return true;    // row i
        if (line_is_word(0, i, 1, 0)) return true;    // column i
    }
    if (line_is_word(0, 0, 1, 1)) return true;        // diagonal
    if (line_is_word(0, 2, 1, -1)) return true;       // other diagonal
    return false;
}

// the game ends at the first word, so the word is made by the player who just played
bool WordTicTacToeBoard::is_win(const Player<char>&) const {
    return has_word();
}

bool WordTicTacToeBoard::is_draw(const Player<char>&) const {
    return n_moves == 9 && !has_word();
}

unique_ptr<Board<char>> WordTicTacToeBoard::clone() const {
    return make_unique<WordTicTacToeBoard>(*this);
}

// every empty cell with every letter from A to Z
vector<Move<char>> WordTicTacToeBoard::get_valid_moves(char) const {
    vector<Move<char>> moves;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == BLANK) {
                for (char letter = 'A'; letter <= 'Z'; letter++) {
                    moves.push_back(Move<char>(i, j, letter));
                }
            }
        }
    }
    return moves;
}

// ================= Smart AI =================

WordTicTacToeMinimaxPlayer::WordTicTacToeMinimaxPlayer(string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {
    srand(time(0));
}

// recursive function: 10 = I make a word, -10 = the opponent makes a word
int WordTicTacToeMinimaxPlayer::search(Board<char>& sim_board, int depth, bool my_turn) const {
    if (depth == 0) return 0;

    Player<char> probe("probe", '1', PlayerType::AI);
    vector<Move<char>> moves = sim_board.get_valid_moves(symbol);
    if (moves.empty()) return 0;

    int best;
    if (my_turn) best = -100;
    else best = 100;

    for (int i = 0; i < moves.size(); i++) {
        sim_board.update_board(moves[i]);
        int score;
        if (sim_board.is_win(probe)) {
            if (my_turn) score = 10;
            else score = -10;
        }
        else {
            score = search(sim_board, depth - 1, !my_turn);
        }

        sim_board.undo_move(moves[i]);          // backtrack

        if (my_turn && score > best) best = score;
        if (!my_turn && score < best) best = score;

        if (best == 10 || best == -10) break;   // can't get better, stop
    }
    return best;
}

optional<Move<char>> WordTicTacToeMinimaxPlayer::choose_move() {
    if (get_board_ptr() == nullptr) return nullopt;

    unique_ptr<Board<char>> sim_board = get_board_ptr()->clone();

    vector<Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    Player<char> probe("probe", '1', PlayerType::AI);

    int best_score = -100;
    vector<Move<char>> best_moves;

    for (int i = 0; i < moves.size(); i++) {
        sim_board->update_board(moves[i]);

        int score;
        if (sim_board->is_win(probe)) score = 10;          // I win now
        else score = search(*sim_board, 1, false);         // can the opponent win after me?

        sim_board->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
        }
        if (score == best_score) {
            best_moves.push_back(moves[i]);
        }
    }

    // choose one of the best moves randomly
    return best_moves[rand() % best_moves.size()];
}

// ================= Console UI =================

WordTicTacToeConsoleUI::WordTicTacToeConsoleUI() : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> WordTicTacToeConsoleUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    char symbols[2] = { '1', '2' };       // players don't have a letter in this game
    string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(labels[i]);
        PlayerType type = prompt_player_type(labels[i]);

        if (type == PlayerType::RANDOM) {
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
        }
        else if (type == PlayerType::AI) {
            players[i] = make_shared<WordTicTacToeMinimaxPlayer>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
        }
    }
    return players;
}

optional<Move<char>> WordTicTacToeConsoleUI::get_human_move(const Player<char>& player) {
    int row, column;
    char letter;

    cout << "\n" << player.get_name() << ", enter row, column (0 to 2) and a letter: ";

    while (!(cin >> row >> column >> letter) ||
        row < 0 || row > 2 || column < 0 || column > 2 ||
        !isalpha(static_cast<unsigned char>(letter))) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Example: 1 1 A : ";
    }

    return Move<char>(row, column, toupper(letter));
}