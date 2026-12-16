#include "InfinityTicTacToe_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(row, column) ||
        (symbol != 'X' && symbol != 'O') ||
        board[row][column] != BLANK ||
        move.has_origin()) {
        return false;
    }

    if (move_history.size() == MAX_MARKS) {
        const PlacedMark oldest = move_history.front();
        board[oldest.row][oldest.column] = BLANK;
        move_history.pop_front();
        removed_history.push_back(oldest);
    }

    board[row][column] = symbol;
    move_history.push_back({ row, column, symbol });
    ++n_moves;
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();

    if (!in_bounds(row, column) ||
        board[row][column] == BLANK ||
        move_history.empty() ||
        move_history.back().row != row ||
        move_history.back().column != column) {
        return false;
    }

    board[row][column] = BLANK;
    move_history.pop_back();

    if (!removed_history.empty()) {
        const PlacedMark restored = removed_history.back();
        removed_history.pop_back();
        board[restored.row][restored.column] = restored.symbol;
        move_history.push_front(restored);
    }

    --n_moves;
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)) {
            return true;
        }
    }

    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
        (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}

InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char InfinityMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::minimax(
    bgf::Board<char>& simulated_board,
    int depth,
    bool is_maximizing) const {

    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (simulated_board.is_win(self_probe)) return 100 - depth;
    if (simulated_board.is_win(opponent_probe)) return depth - 100;
    if (depth >= 8) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : simulated_board.get_valid_moves(symbol)) {
            if (!simulated_board.update_board(move)) continue;
            best_score = std::max(
                best_score,
                minimax(simulated_board, depth + 1, false));
            simulated_board.undo_move(move);
        }
        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : simulated_board.get_valid_moves(opponent_symbol())) {
        if (!simulated_board.update_board(move)) continue;
        best_score = std::min(
            best_score,
            minimax(simulated_board, depth + 1, true));
        simulated_board.undo_move(move);
    }
    return best_score;
}

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> simulated_board = board->clone();
    if (!simulated_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        simulated_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        if (!simulated_board->update_board(move)) continue;
        const int score = minimax(*simulated_board, 0, false);
        simulated_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
InfinityConsoleUI::setup_players() {
    auto create_player =
        [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<InfinityMinimaxPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN);
            }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row;
    int column;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> column) ||
        row < 0 || row > 2 ||
        column < 0 || column > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}


