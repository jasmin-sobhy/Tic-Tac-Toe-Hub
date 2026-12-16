#include "MiserGame.h"

// ===================== MisereBoard =====================

MisereBoard::MisereBoard() :bgf::Board<char>(3, 3, ' ') {
}

bool MisereBoard::update_board(const Move <char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y)) {
        return false;
    }
    if (get_cell(x, y) != ' ') {
        return false;
    }
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool MisereBoard::is_lose(const Player<char>& player) const {

    // Check rows

    if (get_cell(0, 0) == player.get_symbol() &&
        get_cell(0, 1) == player.get_symbol() &&
        get_cell(0, 2) == player.get_symbol()) {
        return true;
    }

    if (get_cell(1, 0) == player.get_symbol() &&
        get_cell(1, 1) == player.get_symbol() &&
        get_cell(1, 2) == player.get_symbol()) {
        return true;
    }

    if (get_cell(2, 0) == player.get_symbol() &&
        get_cell(2, 1) == player.get_symbol() &&
        get_cell(2, 2) == player.get_symbol()) {
        return true;
    }

    // Check columns

    if (get_cell(0, 0) == player.get_symbol() &&
        get_cell(1, 0) == player.get_symbol() &&
        get_cell(2, 0) == player.get_symbol()) {
        return true;
    }

    if (get_cell(0, 1) == player.get_symbol() &&
        get_cell(1, 1) == player.get_symbol() &&
        get_cell(2, 1) == player.get_symbol()) {
        return true;
    }

    if (get_cell(0, 2) == player.get_symbol() &&
        get_cell(1, 2) == player.get_symbol() &&
        get_cell(2, 2) == player.get_symbol()) {
        return true;
    }

    // Check diagonals

    if (get_cell(0, 0) == player.get_symbol() &&
        get_cell(1, 1) == player.get_symbol() &&
        get_cell(2, 2) == player.get_symbol()) {
        return true;
    }

    if (get_cell(0, 2) == player.get_symbol() &&
        get_cell(1, 1) == player.get_symbol() &&
        get_cell(2, 0) == player.get_symbol()) {
        return true;
    }

    return false;
}

bool MisereBoard::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}

bool MisereBoard::is_win(const Player<char>& player) const {
    return false;
}

bool MisereBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != move.get_symbol())
        return false;

    board[x][y] = ' ';
    n_moves--;

    return true;
}

vector<Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (get_cell(i, j) == ' ') {
                moves.push_back(Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}

// ===================== MisereAIPlayer =====================

MisereAIPlayer::MisereAIPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

optional<bgf::Move<char>> MisereAIPlayer::choose_move() {

    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board)
        return nullopt;

    vector<bgf::Move<char>> moves =
        board->get_valid_moves(this->symbol);

    if (moves.empty())
        return nullopt;

    const auto& matrix = board->get_board_matrix();

    for (const auto& move : moves) {

        int x = move.get_x();
        int y = move.get_y();

        bool row = true;
        bool column = true;
        bool diagonal1 = true;
        bool diagonal2 = true;

        for (int j = 0; j < 3; j++) {
            if (j != y && matrix[x][j] != this->symbol)
                row = false;
        }

        for (int i = 0; i < 3; i++) {
            if (i != x && matrix[i][y] != this->symbol)
                column = false;
        }

        if (x != y)
            diagonal1 = false;
        else {
            for (int i = 0; i < 3; i++) {
                if (i != x && matrix[i][i] != this->symbol)
                    diagonal1 = false;
            }
        }

        if (x + y != 2)
            diagonal2 = false;
        else {
            for (int i = 0; i < 3; i++) {
                if (i != x && matrix[i][2 - i] != this->symbol)
                    diagonal2 = false;
            }
        }

        if (!(row || column || diagonal1 || diagonal2))
            return move;
    }

    return moves[0];
}

// ===================== MisereUI =====================

MisereUI::MisereUI() :ConsoleUI<char>() {}

std::array<std::shared_ptr<Player<char>>, 2> MisereUI::setup_players() {
    std::array<std::shared_ptr<Player<char>>, 2> players;

    string name1, name2;
    int choice;

    cout << "Enter Player 1 name: ";
    cin >> name1;

    cout << "Choose Player 1 type:\n";
    cout << "1. Human\n";
    cout << "2. Random\n";
    cout << "3. AI\n";
    cin >> choice;

    if (choice == 1) {
        players[0] = make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);
    }
    else if (choice == 2) {
        players[0] = make_shared<RandomPlayer<char>>(name1, 'X');
    }
    else if (choice == 3) {
        players[0] = make_shared<MisereAIPlayer>(name1, 'X');
    }

    cout << "\nEnter Player 2 name: ";
    cin >> name2;

    cout << "Choose Player 2 type:\n";
    cout << "1. Human\n";
    cout << "2. Random\n";
    cout << "3. AI\n";
    cin >> choice;

    if (choice == 1) {
        players[1] = make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);
    }
    else if (choice == 2) {
        players[1] = make_shared<RandomPlayer<char>>(name2, 'O');
    }
    else if (choice == 3) {
        players[1] = make_shared<MisereAIPlayer>(name2, 'O');
    }

    return players;
}

optional<bgf::Move<char>> MisereUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column: ";
    cin >> x >> y;

    return bgf::Move<char>(x, y, player.get_symbol());
}

// ===================== main =====================
// ملاحظة: main لازم تفضل في ملف واحد بس في المشروع كله.
int main()
{
    auto board = make_shared<MisereBoard>();

    auto ui = make_shared<MisereUI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();

    return 0;
}