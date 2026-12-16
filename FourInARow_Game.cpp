#include "FourInARow_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

int FourInARowBoard::get_drop_row(int column) const {
    if (column < 0 || column >= columns) {
        return -1;
    }
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            return row;
        }
    }
    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if ((symbol != 'X' && symbol != 'O') || move.has_origin() ||
        get_drop_row(column) != row) {
        return false;
    }

    board[row][column] = symbol;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    if (!in_bounds(row, column) || board[row][column] != move.get_symbol() ||
        row != get_drop_row(column) + 1) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}

bool FourInARowBoard::has_four(char symbol) const {
    constexpr int directions[4][2] = {
        { 0, 1 }, { 1, 0 }, { 1, 1 }, { 1, -1 }
    };

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] != symbol) {
                continue;
            }
            for (const auto& direction : directions) {
                const int end_row = row + (CONNECT - 1) * direction[0];
                const int end_column = column + (CONNECT - 1) * direction[1];
                if (!in_bounds(end_row, end_column)) {
                    continue;
                }

                int count = 1;
                for (int step = 1; step < CONNECT; ++step) {
                    if (board[row + step * direction[0]]
                             [column + step * direction[1]] != symbol) {
                        break;
                    }
                    ++count;
                }
                if (count == CONNECT) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInARowBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns;
}

int FourInARowBoard::evaluate_position(char symbol) const {
    const char opponent = symbol == 'X' ? 'O' : 'X';
    int score = 0;

    auto score_window = [&](const std::array<char, CONNECT>& window) {
        int own = 0;
        int other = 0;
        for (char cell : window) {
            own += cell == symbol;
            other += cell == opponent;
        }
        if (other == 0) score += own * own;
        if (own == 0) score -= other * other;
    };

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column <= columns - CONNECT; ++column) {
            std::array<char, CONNECT> window{};
            for (int offset = 0; offset < CONNECT; ++offset) {
                window[offset] = board[row][column + offset];
            }
            score_window(window);
        }
    }

    for (int row = 0; row <= rows - CONNECT; ++row) {
        for (int column = 0; column < columns; ++column) {
            std::array<char, CONNECT> window{};
            for (int offset = 0; offset < CONNECT; ++offset) {
                window[offset] = board[row + offset][column];
            }
            score_window(window);
        }
    }

    for (int row = 0; row <= rows - CONNECT; ++row) {
        for (int column = 0; column <= columns - CONNECT; ++column) {
            std::array<char, CONNECT> window{};
            for (int offset = 0; offset < CONNECT; ++offset) {
                window[offset] = board[row + offset][column + offset];
            }
            score_window(window);
        }
    }

    for (int row = 0; row <= rows - CONNECT; ++row) {
        for (int column = CONNECT - 1; column < columns; ++column) {
            std::array<char, CONNECT> window{};
            for (int offset = 0; offset < CONNECT; ++offset) {
                window[offset] = board[row + offset][column - offset];
            }
            score_window(window);
        }
    }
    return score;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);
    for (int column = 0; column < columns; ++column) {
        const int row = get_drop_row(column);
        if (row >= 0) {
            moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::minimax(
    bgf::Board<char>& simulated_board,
    int depth,
    int max_depth,
    bool maximizing) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (simulated_board.is_win(self_probe)) return 1000 - depth;
    if (simulated_board.is_win(opponent_probe)) return depth - 1000;
    if (simulated_board.is_draw(self_probe) || depth == max_depth) {
        const auto* four_board = dynamic_cast<const FourInARowBoard*>(&simulated_board);
        return four_board ? four_board->evaluate_position(symbol) : 0;
    }

    const char active_symbol = maximizing ? symbol : opponent_symbol();
    const auto moves = simulated_board.get_valid_moves(active_symbol);
    if (moves.empty()) {
        const auto* four_board = dynamic_cast<const FourInARowBoard*>(&simulated_board);
        return four_board ? four_board->evaluate_position(symbol) : 0;
    }

    int best_score = maximizing ? std::numeric_limits<int>::min()
                                : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        if (!simulated_board.update_board(move)) {
            continue;
        }
        const int score = minimax(simulated_board, depth + 1, max_depth, !maximizing);
        simulated_board.undo_move(move);
        best_score = maximizing ? std::max(best_score, score)
                                : std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> simulation = board->clone();
    if (!simulation) {
        return std::nullopt;
    }

    const auto moves = simulation->get_valid_moves(symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    constexpr int MAX_DEPTH = 4;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;
    for (const auto& move : moves) {
        if (!simulation->update_board(move)) {
            continue;
        }
        const int score = minimax(*simulation, 1, MAX_DEPTH, false);
        simulation->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>>
FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board = dynamic_cast<const FourInARowBoard*>(player.get_board_ptr());
    if (!board) {
        return std::nullopt;
    }

    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), choose a column (0 to 6): ";
    while (!(std::cin >> column) || column < 0 || column >= 7 ||
        board->get_drop_row(column) < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid or full column. Choose a column from 0 to 6: ";
    }

    return bgf::Move<char>(board->get_drop_row(column), column, player.get_symbol());
}
