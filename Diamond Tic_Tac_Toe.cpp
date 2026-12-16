#include <iostream>
#include"Diamond.h"
using namespace std;

// ===================== DiamondBoard =====================

DiamondBoard::DiamondBoard() :bgf::Board<char>(5, 5, BLANK) {

}

bool DiamondBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (abs(x - 2) + abs(y - 2) > 2)
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = toupper(symbol);
    n_moves++;

    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const
{
    char sym = toupper(player.get_symbol());

    int dx[4] = { 0, 1, 1, 1 };
    int dy[4] = { 1, 0, 1, -1 };

    // Count connected symbols in both directions
    auto count_line = [&](int x, int y, int d)
        {
            int count = 1;

            for (int sign = -1; sign <= 1; sign += 2)
            {
                int step = 1;

                while (true)
                {
                    int nx = x + sign * step * dx[d];
                    int ny = y + sign * step * dy[d];

                    if (!in_bounds(nx, ny))
                        break;

                    if (abs(nx - 2) + abs(ny - 2) > 2)
                        break;

                    if (board[nx][ny] != sym)
                        break;

                    count++;
                    step++;
                }
            }

            return count;
        };

    // Check every cell
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            if (board[i][j] != sym)
                continue;

            int lengths[4];

            // Count symbols in each direction
            for (int d = 0; d < 4; d++)
            {
                lengths[d] = count_line(i, j, d);
            }

            // Check two different directions
            for (int d = 0; d < 4; d++)
            {
                for (int k = 0; k < 4; k++)
                {
                    if (d != k && lengths[d] >= 3 && lengths[k] >= 4)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const
{
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            if (abs(i - 2) + abs(j - 2) <= 2)
            {
                if (board[i][j] == BLANK)
                    return false;
            }
        }
    }

    return true;
}

vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            if (abs(i - 2) + abs(j - 2) <= 2 &&
                board[i][j] == BLANK)
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ===================== DiamondAIPlayer =====================

DiamondAIPlayer::DiamondAIPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

optional<bgf::Move<char>> DiamondAIPlayer::choose_move()
{
    if (get_board_ptr() == nullptr)
        return nullopt;

    vector<bgf::Move<char>> moves =
        get_board_ptr()->get_valid_moves(get_symbol());

    if (moves.empty())
        return nullopt;

    int min_distance = 100;

    vector<bgf::Move<char>> best_moves;

    for (const auto& move : moves)
    {
        int x = move.get_x();
        int y = move.get_y();

        int distance = abs(x - 2) + abs(y - 2);

        if (distance < min_distance)
        {
            min_distance = distance;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (distance == min_distance)
        {
            best_moves.push_back(move);
        }
    }

    random_device rd;
    mt19937 gen(rd());

    uniform_int_distribution<int> dist(
        0, static_cast<int>(best_moves.size()) - 1
    );

    return best_moves[dist(gen)];
}

// ===================== DiamondUI =====================

DiamondUI::DiamondUI() : bgf::ConsoleUI<char>()
{
}

array<shared_ptr<bgf::Player<char>>, 2> DiamondUI::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    string name1, name2;
    int choice;

    cout << "Enter Player 1 name: ";
    cin >> name1;

    cout << "Choose Player 1 type:\n";
    cout << "1. Human\n";
    cout << "2. Random Computer\n";
    cout << "3. simple AI\n";
    cin >> choice;

    if (choice == 1)
    {
        players[0] = make_shared<bgf::Player<char>>(
            name1, 'X', bgf::PlayerType::HUMAN);
    }
    else if (choice == 2)
    {
        players[0] = make_shared<bgf::RandomPlayer<char>>(
            name1, 'X');
    }
    else
    {
        players[0] = make_shared<DiamondAIPlayer>(
            name1, 'X');
    }

    cout << "\nEnter Player 2 name: ";
    cin >> name2;

    cout << "Choose Player 2 type:\n";
    cout << "1. Human\n";
    cout << "2. Random Computer\n";
    cout << "3. Smart AI\n";
    cin >> choice;

    if (choice == 1)
    {
        players[1] = make_shared<bgf::Player<char>>(
            name2, 'O', bgf::PlayerType::HUMAN);
    }
    else if (choice == 2)
    {
        players[1] = make_shared<bgf::RandomPlayer<char>>(
            name2, 'O');
    }
    else
    {
        players[1] = make_shared<DiamondAIPlayer>(
            name2, 'O');
    }

    return players;
}

optional<bgf::Move<char>> DiamondUI::get_human_move(
    const bgf::Player<char>& player)
{
    int x, y;

    cout << player.get_name() << " ("
        << player.get_symbol() << "), enter row and column: ";

    if (!(cin >> x >> y))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// ===================== playDiamond / main =====================

void playDiamond()
{
    auto board = make_shared<DiamondBoard>();

    auto ui = make_shared<DiamondUI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}

// ملاحظة: main لازم تفضل في ملف واحد بس في المشروع كله.
int main()
{
    playDiamond();
    return 0;
}