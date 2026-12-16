#include "SUS_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

namespace {
constexpr int SUS_LINES[8][3][2] = {
    { { 0, 0 }, { 0, 1 }, { 0, 2 } },
    { { 1, 0 }, { 1, 1 }, { 1, 2 } },
    { { 2, 0 }, { 2, 1 }, { 2, 2 } },
    { { 0, 0 }, { 1, 0 }, { 2, 0 } },
    { { 0, 1 }, { 1, 1 }, { 2, 1 } },
    { { 0, 2 }, { 1, 2 }, { 2, 2 } },
    { { 0, 0 }, { 1, 1 }, { 2, 2 } },
    { { 0, 2 }, { 1, 1 }, { 2, 0 } }
};

char normalize_mark(char mark) {
    if (mark == 's') return 'S';
    if (mark == 'u') return 'U';
    return mark;
}
}

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard::player_index(char player_symbol) const {
    if (player_symbol == 'X') return 0;
    if (player_symbol == 'O') return 1;
    return -1;
}

int SUSBoard::count_sus_lines() const {
    int completed = 0;
    for (const auto& line : SUS_LINES) {
        if (board[line[0][0]][line[0][1]] == 'S' &&
            board[line[1][0]][line[1][1]] == 'U' &&
            board[line[2][0]][line[2][1]] == 'S') {
            ++completed;
        }
    }
    return completed;
}

bool SUSBoard::is_full() const {
    return n_moves == rows * columns;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char mark = normalize_mark(move.get_symbol());

    if (!in_bounds(row, column) || board[row][column] != BLANK ||
        (mark != 'S' && mark != 'U') || move.has_origin()) {
        return false;
    }

    const int scoring_player = n_moves % 2;
    const int completed_before = count_sus_lines();
    board[row][column] = mark;
    const int points = count_sus_lines() - completed_before;
    scores[scoring_player] += points;
    points_by_move.push_back(points);
    move_history.emplace_back(row, column, mark);
    ++n_moves;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char mark = normalize_mark(move.get_symbol());

    if (!in_bounds(row, column) || points_by_move.empty() ||
        move_history.empty() || n_moves == 0 ||
        move_history.back().get_x() != row ||
        move_history.back().get_y() != column ||
        move_history.back().get_symbol() != mark) {
        return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    scores[n_moves % 2] -= points_by_move.back();
    points_by_move.pop_back();
    move_history.pop_back();
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    const int index = player_index(player.get_symbol());
    return is_full() && index >= 0 && scores[index] > scores[1 - index];
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    const int index = player_index(player.get_symbol());
    return is_full() && index >= 0 && scores[index] < scores[1 - index];
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return is_full() && scores[0] == scores[1];
}

int SUSBoard::get_score(char player_symbol) const {
    const int index = player_index(player_symbol);
    return index < 0 ? 0 : scores[index];
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char mark) const {
    mark = normalize_mark(mark);
    std::vector<bgf::Move<char>> moves;
    if ((mark != 'S' && mark != 'U') || is_full()) {
        return moves;
    }

    moves.reserve(static_cast<std::size_t>(rows * columns - n_moves));
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, mark);
            }
        }
    }
    return moves;
}

SUSPlayer::SUSPlayer(
    std::string name,
    char player_symbol,
    char mark,
    bgf::PlayerType type)
    : bgf::Player<char>(std::move(name), player_symbol, type),
      mark(normalize_mark(mark)) {
}

char SUSPlayer::get_mark() const {
    return mark;
}

SUSRandomPlayer::SUSRandomPlayer(std::string name, char player_symbol, char mark)
    : SUSPlayer(std::move(name), player_symbol, mark, bgf::PlayerType::RANDOM) {
}

std::optional<bgf::Move<char>> SUSRandomPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) {
        return std::nullopt;
    }

    const auto moves = current_board->get_valid_moves(mark);
    if (moves.empty()) {
        return std::nullopt;
    }

    std::uniform_int_distribution<std::size_t> distribution(0, moves.size() - 1);
    return moves[distribution(rng)];
}

SUSAIPlayer::SUSAIPlayer(
    std::string name,
    char player_symbol,
    char mark,
    char opponent_mark)
    : SUSPlayer(std::move(name), player_symbol, mark, bgf::PlayerType::AI),
      opponent_mark(normalize_mark(opponent_mark)) {
}

std::optional<bgf::Move<char>> SUSAIPlayer::choose_move() {
    const auto* current_board = dynamic_cast<const SUSBoard*>(get_board_ptr());
    if (!current_board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> simulation = current_board->clone();
    if (!simulation) {
        return std::nullopt;
    }

    const char opponent_symbol = symbol == 'X' ? 'O' : 'X';
    const auto moves = simulation->get_valid_moves(mark);
    if (moves.empty()) {
        return std::nullopt;
    }

    const auto* simulated_sus = static_cast<const SUSBoard*>(simulation.get());
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        if (!simulation->update_board(move)) {
            continue;
        }

        const auto replies = simulation->get_valid_moves(opponent_mark);
        int move_score = simulated_sus->get_score(symbol) -
            simulated_sus->get_score(opponent_symbol);
        if (!replies.empty()) {
            move_score = std::numeric_limits<int>::max();
            for (const auto& reply : replies) {
                if (!simulation->update_board(reply)) {
                    continue;
                }
                const int reply_score = simulated_sus->get_score(symbol) -
                    simulated_sus->get_score(opponent_symbol);
                simulation->undo_move(reply);
                move_score = std::min(move_score, reply_score);
            }
        }

        simulation->undo_move(move);
        if (move_score > best_score) {
            best_score = move_score;
            best_move = move;
        }
    }
    return best_move;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

char SUSConsoleUI::prompt_mark(const std::string& label, char required_mark) {
    char mark;
    std::cout << "Choose " << label << "'s letter (S or U): ";
    while (!(std::cin >> mark) ||
        (normalize_mark(mark) != 'S' && normalize_mark(mark) != 'U') ||
        (required_mark != '\0' && normalize_mark(mark) != required_mark)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        if (required_mark != '\0') {
            std::cout << label << " must use " << required_mark
                << " because Player 1 chose " << (required_mark == 'S' ? 'U' : 'S')
                << ". Enter " << required_mark << ": ";
        }
        else {
            std::cout << "Enter S or U: ";
        }
    }
    return normalize_mark(mark);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    const std::string name_1 = prompt_player_name("Player 1");
    const char mark_1 = prompt_mark("Player 1");
    const bgf::PlayerType type_1 = prompt_player_type("Player 1");

    const std::string name_2 = prompt_player_name("Player 2");
    const char mark_2 = mark_1 == 'S' ? 'U' : 'S';
    const char selected_mark_2 = prompt_mark("Player 2", mark_2);
    const bgf::PlayerType type_2 = prompt_player_type("Player 2");

    auto create_player = [](const std::string& name, char symbol, char mark,
        char opponent_mark, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>> {
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<SUSRandomPlayer>(name, symbol, mark);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSAIPlayer>(name, symbol, mark, opponent_mark);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<SUSPlayer>(
                name, symbol, mark, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player(name_1, 'X', mark_1, selected_mark_2, type_1),
        create_player(name_2, 'O', selected_mark_2, mark_1, type_2)
    };
}

std::optional<bgf::Move<char>>
SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* sus_player = dynamic_cast<const SUSPlayer*>(&player);
    if (!sus_player) {
        return std::nullopt;
    }

    int row;
    int column;
    std::cout << "\n" << player.get_name() << " (" << sus_player->get_mark()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> column) || row < 0 || row > 2 ||
        column < 0 || column > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(row, column, sus_player->get_mark());
}
