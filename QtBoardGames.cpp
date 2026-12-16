#include "BoardGame_Framework.h"
#include "DiamondTicTacToe_Game.h"
#include "FourInARow_Game.h"
#include "InfinityTicTacToe_Game.h"
#include "MemoryTicTacToe_Game.h"
#include "MisereTicTacToe_Game.h"
#include "NumericalTicTacToe_Game.h"
#include "PyramidTicTacToe_Game.h"
#include "SUS_Game.h"
#include "TicTacToe4x4_Game.h"
#include "TicTacToe5x5_Game.h"
#include "WordTicTacToe_Game.h"
#include "XO_Game.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QPaintEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace {

class ModernComboBox final : public QComboBox {
public:
    using QComboBox::QComboBox;

protected:
    void paintEvent(QPaintEvent* event) override {
        QComboBox::paintEvent(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QPen pen(isEnabled() ? QColor("#b8c8dd") : QColor("#66758c"));
        pen.setWidthF(2.0);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);

        const qreal centerX = width() - 17.0;
        const qreal centerY = height() / 2.0;
        QPainterPath chevron;
        chevron.moveTo(centerX - 4.0, centerY - 2.0);
        chevron.lineTo(centerX, centerY + 2.0);
        chevron.lineTo(centerX + 4.0, centerY - 2.0);
        painter.drawPath(chevron);
    }
};

enum class GameKind {
    XO,
    SUS,
    FourInARow,
    FiveByFive,
    Word,
    Misere,
    Diamond,
    FourByFour,
    Pyramid,
    Numerical,
    Infinity,
    Memory
};

struct GameChoice {
    const char* name;
    GameKind kind;
};

const GameChoice GAME_CHOICES[] = {
    { "Classic X-O (3x3)", GameKind::XO },
    { "SUS", GameKind::SUS },
    { "Four-in-a-row", GameKind::FourInARow },
    { "5x5 Tic-Tac-Toe", GameKind::FiveByFive },
    { "Word Tic-Tac-Toe", GameKind::Word },
    { "Misere Tic-Tac-Toe", GameKind::Misere },
    { "Diamond Tic-Tac-Toe", GameKind::Diamond },
    { "4x4 Tic-Tac-Toe", GameKind::FourByFour },
    { "Pyramid Tic-Tac-Toe", GameKind::Pyramid },
    { "Numerical Tic-Tac-Toe", GameKind::Numerical },
    { "Infinity Tic-Tac-Toe", GameKind::Infinity },
    { "Memory Tic-Tac-Toe", GameKind::Memory }
};

bool supportsSmartPlayer(GameKind kind) {
    switch (kind) {
    case GameKind::XO:
    case GameKind::SUS:
    case GameKind::FourInARow:
    case GameKind::FiveByFive:
    case GameKind::Word:
    case GameKind::Misere:
    case GameKind::Diamond:
    case GameKind::Infinity:
        return true;
    default:
        return false;
    }
}

class GameSession {
public:
    virtual ~GameSession() = default;
    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual QString cellText(int row, int column) const = 0;
    virtual QString turnText() const = 0;
    virtual QString scoreText() const = 0;
    virtual bool isOver() const = 0;
    virtual bool isHumanTurn() const = 0;
    virtual bool submit(int row, int column, QChar letter, int number,
        std::optional<std::pair<int, int>> origin) = 0;
    virtual bool stepComputer() = 0;
    virtual bool isMovementGame() const = 0;
    virtual bool isDropGame() const = 0;
};

template <typename T>
class TypedGameSession final : public GameSession {
public:
    using BoardType = bgf::Board<T>;
    using PlayerType = bgf::Player<T>;
    using EngineType = bgf::GameEngine<T>;

    TypedGameSession(std::shared_ptr<BoardType> board,
        std::array<std::shared_ptr<PlayerType>, 2> players, GameKind kind)
        : board_(std::move(board)), players_(std::move(players)),
          engine_(board_, players_), kind_(kind) {}

    int rows() const override {
        return board_->get_rows();
    }

    int columns() const override {
        return board_->get_columns();
    }

    QString cellText(int row, int column) const override {
        const auto matrix = board_->get_display_matrix();
        const T value = matrix[static_cast<std::size_t>(row)]
                              [static_cast<std::size_t>(column)];
        if constexpr (std::is_same_v<T, char>) {
            return value == ' ' || value == '#' ? QString() : QString(QChar(value));
        }
        else {
            return value == 0 ? QString() : QString::number(value);
        }
    }

    QString turnText() const override {
        if (engine_.get_status() != bgf::GameStatus::IN_PROGRESS) {
            return QString::fromStdString(engine_.get_status_message());
        }
        const auto& player = engine_.get_current_player();
        QString text = QStringLiteral("%1's turn").arg(
            QString::fromStdString(player.get_name()));
        if constexpr (std::is_same_v<T, char>) {
            if (kind_ == GameKind::SUS) {
                const auto* susPlayer = dynamic_cast<const SUSPlayer*>(&player);
                if (susPlayer) {
                    text += QStringLiteral(" (%1)").arg(QChar(susPlayer->get_mark()));
                }
            }
            else if (kind_ != GameKind::Word) {
                text += QStringLiteral(" (%1)").arg(QChar(player.get_symbol()));
            }
        }
        return text;
    }

    QString scoreText() const override {
        if constexpr (std::is_same_v<T, char>) {
            if (kind_ == GameKind::SUS) {
                const auto* susBoard = dynamic_cast<const SUSBoard*>(board_.get());
                if (susBoard) {
                    return QStringLiteral("SUS score  |  %1: %2     %3: %4")
                        .arg(QString::fromStdString(players_[0]->get_name()))
                        .arg(susBoard->get_score('X'))
                        .arg(QString::fromStdString(players_[1]->get_name()))
                        .arg(susBoard->get_score('O'));
                }
            }
        }
        return QString();
    }

    bool isOver() const override {
        return engine_.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    bool isHumanTurn() const override {
        return engine_.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    bool submit(int row, int column, QChar letter, int number,
        std::optional<std::pair<int, int>> origin) override {
        if (isOver() || !isHumanTurn()) {
            return false;
        }

        const auto& player = engine_.get_current_player();
        const T symbol = moveSymbol(player, letter, number);
        const auto moves = legalMoves(player, symbol);

        for (const auto& move : moves) {
            if (kind_ == GameKind::FourInARow) {
                if (move.get_y() == column) {
                    return engine_.submit_move(move);
                }
            }
            else if (kind_ == GameKind::FourByFour) {
                if (origin && move.get_origin() == origin &&
                    move.get_x() == row && move.get_y() == column) {
                    return engine_.submit_move(move);
                }
            }
            else if (move.get_x() == row && move.get_y() == column &&
                move.get_symbol() == symbol) {
                return engine_.submit_move(move);
            }
        }
        return false;
    }

    bool stepComputer() override {
        return engine_.step_ai();
    }

    bool isMovementGame() const override {
        return kind_ == GameKind::FourByFour;
    }

    bool isDropGame() const override {
        return kind_ == GameKind::FourInARow;
    }

    std::vector<bgf::Move<T>> validMovesForCurrentPlayer() const {
        const auto& player = engine_.get_current_player();
        return legalMoves(player, moveSymbol(player, QChar('A'), 1));
    }

private:
    T moveSymbol(const PlayerType& player, QChar letter, int number) const {
        if constexpr (std::is_same_v<T, char>) {
            if (kind_ == GameKind::SUS) {
                const auto* susPlayer = dynamic_cast<const SUSPlayer*>(&player);
                return susPlayer ? susPlayer->get_mark() : 'S';
            }
            if (kind_ == GameKind::Word) {
                return letter.toUpper().toLatin1();
            }
            return player.get_symbol();
        }
        else {
            return number;
        }
    }

    std::vector<bgf::Move<T>> legalMoves(const PlayerType& player, T symbol) const {
        if constexpr (std::is_same_v<T, char>) {
            if (kind_ == GameKind::SUS) {
                const auto* susPlayer = dynamic_cast<const SUSPlayer*>(&player);
                if (!susPlayer) {
                    return {};
                }
                return board_->get_valid_moves(susPlayer->get_mark());
            }
            return board_->get_valid_moves(symbol);
        }
        else {
            return board_->get_valid_moves(player.get_symbol());
        }
    }

    std::shared_ptr<BoardType> board_;
    std::array<std::shared_ptr<PlayerType>, 2> players_;
    EngineType engine_;
    GameKind kind_;
};

template <typename T>
using PlayerPair = std::array<std::shared_ptr<bgf::Player<T>>, 2>;

std::shared_ptr<bgf::Player<char>> makeCharPlayer(
    GameKind kind, const QString& name, char symbol, int typeIndex, char susMark) {
    const std::string playerName = name.toStdString();
    if (kind == GameKind::SUS) {
        if (typeIndex == 1) {
            return std::make_shared<SUSRandomPlayer>(playerName, symbol, susMark);
        }
        if (typeIndex == 2) {
            const char opponentMark = susMark == 'S' ? 'U' : 'S';
            return std::make_shared<SUSAIPlayer>(
                playerName, symbol, susMark, opponentMark);
        }
        return std::make_shared<SUSPlayer>(
            playerName, symbol, susMark, bgf::PlayerType::HUMAN);
    }
    if (typeIndex == 1) {
        return std::make_shared<bgf::RandomPlayer<char>>(playerName, symbol);
    }
    if (typeIndex == 2) {
        switch (kind) {
        case GameKind::XO:
            return std::make_shared<XOMinimaxPlayer>(playerName, symbol);
        case GameKind::FourInARow:
            return std::make_shared<FourInARowMinimaxPlayer>(playerName, symbol);
        case GameKind::FiveByFive:
            return std::make_shared<TicTacToe5x5MinimaxPlayer>(playerName, symbol);
        case GameKind::Word:
            return std::make_shared<WordTicTacToeMinimaxPlayer>(playerName, symbol);
        case GameKind::Misere:
            return std::make_shared<MisereAIPlayer>(playerName, symbol);
        case GameKind::Diamond:
            return std::make_shared<DiamondAIPlayer>(playerName, symbol);
        case GameKind::Infinity:
            return std::make_shared<InfinityMinimaxPlayer>(playerName, symbol);
        default:
            break;
        }
    }
    return std::make_shared<bgf::Player<char>>(
        playerName, symbol, bgf::PlayerType::HUMAN);
}

class BoardGamesWindow final : public QMainWindow {
public:
    BoardGamesWindow() {
        setWindowTitle(QStringLiteral("BoardGames"));
        resize(1120, 900);
        setMinimumSize(820, 680);
        buildUi();
        updatePlayerTypeChoices();
        updateBoard();
    }

private:
    void buildUi() {
        auto* central = new QWidget(this);
        central->setObjectName(QStringLiteral("appRoot"));
        auto* page = new QVBoxLayout(central);
        page->setContentsMargins(30, 26, 30, 26);
        page->setSpacing(18);

        auto* header = new QHBoxLayout;
        auto* brandMark = new QLabel(QStringLiteral("BG"));
        brandMark->setObjectName(QStringLiteral("brandMark"));
        auto* brandCopy = new QVBoxLayout;
        brandCopy->setSpacing(2);
        auto* title = new QLabel(QStringLiteral("Board Games"));
        title->setObjectName(QStringLiteral("title"));
        auto* subtitle = new QLabel(QStringLiteral("Choose a game. Make your move."));
        subtitle->setObjectName(QStringLiteral("subtitle"));
        brandCopy->addWidget(title);
        brandCopy->addWidget(subtitle);
        header->addWidget(brandMark, 0, Qt::AlignVCenter);
        header->addLayout(brandCopy);
        header->addStretch();
        auto* appBadge = new QLabel(QStringLiteral("DESKTOP EDITION"));
        appBadge->setObjectName(QStringLiteral("appBadge"));
        header->addWidget(appBadge, 0, Qt::AlignTop);
        page->addLayout(header);

        auto* setup = new QFrame;
        setup->setObjectName(QStringLiteral("setupCard"));
        auto* setupCardLayout = new QVBoxLayout(setup);
        setupCardLayout->setContentsMargins(20, 18, 20, 20);
        setupCardLayout->setSpacing(14);

        auto* setupHeading = new QHBoxLayout;
        auto* setupTitle = new QLabel(QStringLiteral("Match setup"));
        setupTitle->setObjectName(QStringLiteral("sectionTitle"));
        auto* setupSubtitle = new QLabel(QStringLiteral("Choose your board and players"));
        setupSubtitle->setObjectName(QStringLiteral("mutedLabel"));
        setupHeading->addWidget(setupTitle);
        setupHeading->addSpacing(10);
        setupHeading->addWidget(setupSubtitle);
        setupHeading->addStretch();
        setupCardLayout->addLayout(setupHeading);

        auto* setupLayout = new QGridLayout;
        setupLayout->setContentsMargins(0, 0, 0, 0);
        setupLayout->setHorizontalSpacing(12);
        setupLayout->setVerticalSpacing(7);

        gameBox_ = new ModernComboBox;
        for (const auto& choice : GAME_CHOICES) {
            gameBox_->addItem(QString::fromUtf8(choice.name),
                static_cast<int>(choice.kind));
        }
        nameBoxes_[0] = new QLineEdit(QStringLiteral("Player 1"));
        nameBoxes_[1] = new QLineEdit(QStringLiteral("Player 2"));
        typeBoxes_[0] = new ModernComboBox;
        typeBoxes_[1] = new ModernComboBox;
        gameBox_->setMinimumWidth(178);
        nameBoxes_[0]->setMinimumWidth(130);
        nameBoxes_[1]->setMinimumWidth(130);
        typeBoxes_[0]->setMinimumWidth(112);
        typeBoxes_[1]->setMinimumWidth(112);
        playButton_ = new QPushButton(QStringLiteral("Start game"));
        playButton_->setObjectName(QStringLiteral("primaryButton"));

        setupLayout->addWidget(makeFieldLabel(QStringLiteral("GAME")), 0, 0);
        setupLayout->addWidget(makeFieldLabel(QStringLiteral("PLAYER 1")), 0, 1);
        setupLayout->addWidget(makeFieldLabel(QStringLiteral("CONTROL")), 0, 2);
        setupLayout->addWidget(makeFieldLabel(QStringLiteral("PLAYER 2")), 0, 3);
        setupLayout->addWidget(makeFieldLabel(QStringLiteral("CONTROL")), 0, 4);
        setupLayout->addWidget(gameBox_, 1, 0);
        setupLayout->addWidget(nameBoxes_[0], 1, 1);
        setupLayout->addWidget(typeBoxes_[0], 1, 2);
        setupLayout->addWidget(nameBoxes_[1], 1, 3);
        setupLayout->addWidget(typeBoxes_[1], 1, 4);
        setupLayout->addWidget(playButton_, 1, 5);
        setupLayout->setColumnStretch(0, 2);
        setupLayout->setColumnStretch(1, 2);
        setupLayout->setColumnStretch(3, 2);
        setupCardLayout->addLayout(setupLayout);
        page->addWidget(setup);

        auto* boardCard = new QFrame;
        boardCard->setObjectName(QStringLiteral("boardCard"));
        auto* boardLayout = new QVBoxLayout(boardCard);
        boardLayout->setContentsMargins(24, 22, 24, 24);
        boardLayout->setSpacing(12);

        auto* boardHeader = new QHBoxLayout;
        auto* statusCopy = new QVBoxLayout;
        statusCopy->setSpacing(3);
        gameLabel_ = new QLabel(QStringLiteral("READY TO PLAY"));
        gameLabel_->setObjectName(QStringLiteral("eyebrow"));
        turnLabel_ = new QLabel(QStringLiteral("Choose a game to begin"));
        turnLabel_->setObjectName(QStringLiteral("turnLabel"));
        statusCopy->addWidget(gameLabel_);
        statusCopy->addWidget(turnLabel_);
        scoreLabel_ = new QLabel;
        scoreLabel_->setObjectName(QStringLiteral("scoreLabel"));
        scoreLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        boardHeader->addLayout(statusCopy);
        boardHeader->addStretch();
        boardHeader->addWidget(scoreLabel_);
        boardLayout->addLayout(boardHeader);

        instructionLabel_ = new QLabel(QStringLiteral("Set up a match to get started."));
        instructionLabel_->setObjectName(QStringLiteral("instructionLabel"));
        instructionLabel_->setAlignment(Qt::AlignHCenter);
        boardLayout->addWidget(instructionLabel_);

        gridWidget_ = new QWidget;
        gridWidget_->setObjectName(QStringLiteral("boardGrid"));
        grid_ = new QGridLayout(gridWidget_);
        grid_->setSpacing(9);
        grid_->setAlignment(Qt::AlignCenter);
        boardLayout->addWidget(gridWidget_, 1, Qt::AlignCenter);
        page->addWidget(boardCard, 1);

        optionsCard_ = new QFrame;
        optionsCard_->setObjectName(QStringLiteral("optionsCard"));
        auto* options = new QHBoxLayout(optionsCard_);
        options->setContentsMargins(18, 13, 18, 13);
        options->setSpacing(10);
        auto* optionsTitle = new QLabel(QStringLiteral("MOVE OPTIONS"));
        optionsTitle->setObjectName(QStringLiteral("eyebrow"));
        options->addWidget(optionsTitle);
        options->addSpacing(8);
        wordLabel_ = new QLabel(QStringLiteral("LETTER"));
        wordLabel_->setObjectName(QStringLiteral("fieldLabel"));
        options->addWidget(wordLabel_);
        letterBox_ = new ModernComboBox;
        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            letterBox_->addItem(QString(QChar(letter)));
        }
        letterBox_->setMinimumWidth(90);
        options->addWidget(letterBox_);
        numberLabel_ = new QLabel(QStringLiteral("NUMBER"));
        numberLabel_->setObjectName(QStringLiteral("fieldLabel"));
        options->addWidget(numberLabel_);
        numberBox_ = new ModernComboBox;
        for (int number = 1; number <= 9; ++number) {
            numberBox_->addItem(QString::number(number), number);
        }
        numberBox_->setMinimumWidth(90);
        options->addWidget(numberBox_);
        auto* optionsHint = new QLabel(QStringLiteral("Only shown when a game needs extra input"));
        optionsHint->setObjectName(QStringLiteral("mutedLabel"));
        options->addStretch();
        options->addWidget(optionsHint);
        page->addWidget(optionsCard_);

        setCentralWidget(central);
        connect(gameBox_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int) {
                updatePlayerTypeChoices();
                if (!session_) updateBoard();
            });
        connect(playButton_, &QPushButton::clicked, this, [this] { startGame(); });
        setStyleSheet(QStringLiteral(
            "QMainWindow, QWidget { color: #e8edf8; font-family: 'Segoe UI'; font-size: 14px; }"
            "QWidget#appRoot { background: #0b1020; }"
            "QLabel { background: transparent; }"
            "QLabel#brandMark { background: #17243a; color: #72e1ce; border: 1px solid #29415b; "
            "border-radius: 15px; font-size: 18px; font-weight: 900; min-width: 54px; "
            "max-width: 54px; min-height: 54px; max-height: 54px; qproperty-alignment: AlignCenter; }"
            "QLabel#title { font-size: 27px; font-weight: 750; color: #f5f7ff; }"
            "QLabel#subtitle, QLabel#mutedLabel { color: #8997ae; }"
            "QLabel#appBadge { color: #91a0b7; background: #131c2d; border: 1px solid #25334b; "
            "border-radius: 10px; padding: 8px 12px; font-size: 10px; font-weight: 700; "
            "letter-spacing: 1px; }"
            "QFrame#setupCard, QFrame#boardCard, QFrame#optionsCard { background: #121a2a; "
            "border: 1px solid #25334a; border-radius: 18px; }"
            "QLabel#sectionTitle { color: #f0f3fb; font-size: 16px; font-weight: 700; }"
            "QLabel#fieldLabel, QLabel#eyebrow { color: #8695ad; font-size: 10px; "
            "font-weight: 800; letter-spacing: 1px; }"
            "QLabel#turnLabel { color: #ecf1fb; font-size: 22px; font-weight: 700; }"
            "QLabel#scoreLabel { color: #8fe1cf; font-size: 13px; font-weight: 600; }"
            "QLabel#instructionLabel { color: #95a3ba; font-size: 13px; padding: 3px; }"
            "QComboBox, QLineEdit { background: #0d1524; color: #e7edf8; "
            "border: 1px solid #2a3851; border-radius: 9px; padding: 10px 11px; "
            "selection-background-color: #426d79; }"
            "QComboBox:focus, QLineEdit:focus { border: 1px solid #66cdbd; }"
            "QComboBox::drop-down { border: none; width: 26px; }"
            "QComboBox::drop-down { subcontrol-origin: padding; "
            "subcontrol-position: right center; width: 34px; "
            "border-left: 1px solid #2a3851; }"
            "QComboBox::down-arrow { image: none; width: 0px; height: 0px; }"
            "QComboBox::drop-down:hover { background: #1b2a3f; }"
            "QComboBox QAbstractItemView { background: #172236; color: #e7edf8; "
            "selection-background-color: #275b5c; border: 1px solid #32425b; "
            "outline: 0; padding: 5px; }"
            "QPushButton#primaryButton { background: #6ce0c7; color: #08201c; border: none; "
            "border-radius: 10px; padding: 11px 18px; font-size: 14px; font-weight: 800; }"
            "QPushButton#primaryButton:hover { background: #8af0dc; }"
            "QPushButton#boardCell { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, "
            "stop:0 #202d43, stop:1 #182338); color: #eaf0fb; border: 1px solid #34445e; "
            "border-radius: 13px; font-size: 27px; font-weight: 750; }"
            "QPushButton#boardCell:enabled:hover { background: #293b53; border: 1px solid #6ce0c7; }"
            "QPushButton#boardCell:disabled { background: #131d2d; color: #59677d; "
            "border: 1px solid #202c40; }"
            "QPushButton#boardCell:disabled[previewCell=\"true\"] { background: #18243a; "
            "border: 1px solid #34445e; color: #687890; }"
            "QPushButton#boardCell[mark=\"X\"] { color: #74e6d1; }"
            "QPushButton#boardCell[mark=\"O\"] { color: #ffbd7a; }"
            "QPushButton#boardCell[mark=\"word\"] { color: #c4b5fd; }"
            "QPushButton#boardCell:disabled[mark=\"X\"] { background: #142a30; "
            "border-color: #28505a; color: #74e6d1; }"
            "QPushButton#boardCell:disabled[mark=\"O\"] { background: #30251d; "
            "border-color: #55402b; color: #ffbd7a; }"
            "QPushButton#boardCell[selectedCell=\"true\"] { background: #204c4b; "
            "border: 2px solid #6ce0c7; color: #c4fff2; }"));
    }

    static QLabel* makeFieldLabel(const QString& text) {
        auto* label = new QLabel(text);
        label->setObjectName(QStringLiteral("fieldLabel"));
        return label;
    }

    GameKind selectedGame() const {
        return static_cast<GameKind>(gameBox_->currentData().toInt());
    }

    static QString gameInstruction(GameKind kind) {
        switch (kind) {
        case GameKind::SUS:
            return QStringLiteral("Complete S-U-S lines to score points. The higher score wins.");
        case GameKind::FourInARow:
            return QStringLiteral("Click any open space in a column to drop your piece.");
        case GameKind::Word:
            return QStringLiteral("Choose a letter below, then place it in an empty square.");
        case GameKind::FourByFour:
            return QStringLiteral("Select one of your pieces, then move it to a neighboring space.");
        case GameKind::Numerical:
            return QStringLiteral("Choose a legal number below, then select an empty square.");
        case GameKind::Memory:
            return QStringLiteral("Remember the board: pieces are hidden between turns.");
        default:
            return QStringLiteral("Select an open square to place your mark.");
        }
    }

    void updatePlayerTypeChoices() {
        const bool smart = supportsSmartPlayer(selectedGame());
        for (auto* box : typeBoxes_) {
            const QString selected = box->currentData().toString();
            box->clear();
            box->addItem(QStringLiteral("Human"), QStringLiteral("human"));
            box->addItem(QStringLiteral("Random"), QStringLiteral("random"));
            if (smart) {
                box->addItem(QStringLiteral("Smart AI"), QStringLiteral("smart"));
            }
            const int index = box->findData(selected);
            box->setCurrentIndex(index >= 0 ? index : 0);
        }
    }

    int playerTypeIndex(int player) const {
        const QString type = typeBoxes_[player]->currentData().toString();
        return type == QStringLiteral("random") ? 1 :
            type == QStringLiteral("smart") ? 2 : 0;
    }

    void startGame() {
        const GameKind kind = selectedGame();
        activeGame_ = kind;
        QString name1 = nameBoxes_[0]->text().trimmed();
        QString name2 = nameBoxes_[1]->text().trimmed();
        if (name1.isEmpty()) name1 = QStringLiteral("Player X");
        if (name2.isEmpty()) name2 = QStringLiteral("Player O");
        const int type1 = playerTypeIndex(0);
        const int type2 = playerTypeIndex(1);

        switch (kind) {
        case GameKind::XO: {
            auto board = std::make_shared<XOBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::SUS: {
            auto board = std::make_shared<SUSBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::FourInARow: {
            auto board = std::make_shared<FourInARowBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::FiveByFive: {
            auto board = std::make_shared<TicTacToe5x5Board>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::Word: {
            auto board = std::make_shared<WordTicTacToeBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, '1', type1, 'S'),
                makeCharPlayer(kind, name2, '2', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::Misere: {
            auto board = std::make_shared<MisereBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::Diamond: {
            auto board = std::make_shared<DiamondBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::FourByFour: {
            auto board = std::make_shared<TicTacToe4x4Board>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            selectedOrigin_.reset();
            break;
        }
        case GameKind::Pyramid: {
            auto board = std::make_shared<PyramidBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::Numerical: {
            auto board = std::make_shared<NumericalBoard>();
            PlayerPair<int> players = {
                makeNumberPlayer(name1, 1, type1),
                makeNumberPlayer(name2, 2, type2)
            };
            session_ = std::make_unique<TypedGameSession<int>>(board, players, kind);
            break;
        }
        case GameKind::Infinity: {
            auto board = std::make_shared<InfinityBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        case GameKind::Memory: {
            auto board = std::make_shared<MemoryTicTacToeBoard>();
            PlayerPair<char> players = {
                makeCharPlayer(kind, name1, 'X', type1, 'S'),
                makeCharPlayer(kind, name2, 'O', type2, 'U')
            };
            session_ = std::make_unique<TypedGameSession<char>>(board, players, kind);
            break;
        }
        }

        selectedOrigin_.reset();
        updateBoard();
        scheduleComputerMove();
    }

    static std::shared_ptr<bgf::Player<int>> makeNumberPlayer(
        const QString& name, int symbol, int typeIndex) {
        const std::string playerName = name.toStdString();
        if (typeIndex == 1) {
            return std::make_shared<bgf::RandomPlayer<int>>(playerName, symbol);
        }
        return std::make_shared<bgf::Player<int>>(
            playerName, symbol, bgf::PlayerType::HUMAN);
    }

    bool canClick(int row, int column) const {
        if (!session_ || session_->isOver() || !session_->isHumanTurn()) {
            return false;
        }
        if (session_->isMovementGame()) {
            return selectedOrigin_.has_value()
                ? movementDestinationIsLegal(row, column)
                : movementOriginIsLegal(row, column);
        }
        const auto* session = dynamic_cast<const TypedGameSession<char>*>(session_.get());
        if (!session) {
            const auto* numberSession =
                dynamic_cast<const TypedGameSession<int>*>(session_.get());
            if (!numberSession) return false;
            const auto moves = numberSession->validMovesForCurrentPlayer();
            return std::any_of(moves.begin(), moves.end(), [row, column](const auto& move) {
                return move.get_x() == row && move.get_y() == column;
            });
        }
        const auto moves = session->validMovesForCurrentPlayer();
        return std::any_of(moves.begin(), moves.end(), [this, row, column](const auto& move) {
            return session_->isDropGame()
                ? move.get_y() == column
                : move.get_x() == row && move.get_y() == column;
        });
    }

    bool movementOriginIsLegal(int row, int column) const {
        const auto* session = dynamic_cast<const TypedGameSession<char>*>(session_.get());
        if (!session) return false;
        const auto moves = session->validMovesForCurrentPlayer();
        return std::any_of(moves.begin(), moves.end(), [row, column](const auto& move) {
            return move.get_origin() == std::make_optional(std::make_pair(row, column));
        });
    }

    bool movementDestinationIsLegal(int row, int column) const {
        const auto* session = dynamic_cast<const TypedGameSession<char>*>(session_.get());
        if (!session || !selectedOrigin_) return false;
        const auto moves = session->validMovesForCurrentPlayer();
        return std::any_of(moves.begin(), moves.end(),
            [this, row, column](const auto& move) {
                return move.get_origin() == selectedOrigin_ &&
                    move.get_x() == row && move.get_y() == column;
            });
    }

    void handleCellClick(int row, int column) {
        if (!session_ || !canClick(row, column)) {
            return;
        }
        if (session_->isMovementGame() && !selectedOrigin_) {
            selectedOrigin_ = std::make_pair(row, column);
            updateBoard();
            return;
        }
        const bool success = session_->submit(row, column,
            letterBox_->currentText().isEmpty() ? QChar('A') : letterBox_->currentText().at(0),
            numberBox_->currentData().toInt(), selectedOrigin_);
        if (!success) {
            turnLabel_->setText(QStringLiteral("That move is not valid — try another cell."));
            return;
        }
        selectedOrigin_.reset();
        updateBoard();
        scheduleComputerMove();
    }

    void updateBoard() {
        while (QLayoutItem* item = grid_->takeAt(0)) {
            delete item->widget();
            delete item;
        }
        if (!session_) {
            turnLabel_->setText(QStringLiteral("Choose a game to begin"));
            scoreLabel_->clear();
            gameLabel_->setText(QStringLiteral("READY TO PLAY"));
            instructionLabel_->setText(QStringLiteral("Set up a match to get started."));
            optionsCard_->setVisible(false);
            for (int row = 0; row < 3; ++row) {
                for (int column = 0; column < 3; ++column) {
                    auto* cell = new QPushButton;
                    cell->setObjectName(QStringLiteral("boardCell"));
                    cell->setProperty("mark", QStringLiteral("empty"));
                    cell->setProperty("previewCell", true);
                    cell->setFixedSize(78, 78);
                    cell->setEnabled(false);
                    grid_->addWidget(cell, row, column);
                }
            }
            return;
        }
        QString activeGameName = QStringLiteral("Board game");
        for (const auto& choice : GAME_CHOICES) {
            if (choice.kind == activeGame_) {
                activeGameName = QString::fromUtf8(choice.name);
                break;
            }
        }
        gameLabel_->setText(activeGameName.toUpper());
        turnLabel_->setText(session_->turnText());
        scoreLabel_->setText(session_->scoreText());
        scoreLabel_->setVisible(!scoreLabel_->text().isEmpty());
        instructionLabel_->setText(gameInstruction(activeGame_));
        if (auto* numbers = dynamic_cast<TypedGameSession<int>*>(session_.get())) {
            const auto moves = numbers->validMovesForCurrentPlayer();
            numberBox_->clear();
            std::vector<int> availableNumbers;
            for (const auto& move : moves) {
                if (std::find(availableNumbers.begin(), availableNumbers.end(),
                        move.get_symbol()) == availableNumbers.end()) {
                    availableNumbers.push_back(move.get_symbol());
                }
            }
            for (int number : availableNumbers) {
                numberBox_->addItem(QString::number(number), number);
            }
        }
        const int maxDimension = std::max(session_->rows(), session_->columns());
        const int cellSize = maxDimension >= 7 ? 58 : maxDimension >= 5 ? 66 : 78;
        for (int row = 0; row < session_->rows(); ++row) {
            for (int column = 0; column < session_->columns(); ++column) {
                auto* cell = new QPushButton(session_->cellText(row, column));
                cell->setObjectName(QStringLiteral("boardCell"));
                cell->setFixedSize(cellSize, cellSize);
                cell->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
                const bool enabled = canClick(row, column);
                cell->setEnabled(enabled);
                cell->setCursor(enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
                const QString mark = cell->text() == QStringLiteral("X") ||
                        cell->text() == QStringLiteral("O")
                    ? cell->text()
                    : !cell->text().isEmpty() && activeGame_ == GameKind::Word
                        ? QStringLiteral("word")
                        : QStringLiteral("empty");
                cell->setProperty("mark", mark);
                const bool selected = selectedOrigin_ &&
                    selectedOrigin_->first == row && selectedOrigin_->second == column;
                cell->setProperty("selectedCell", selected);
                connect(cell, &QPushButton::clicked, this, [this, row, column] {
                    handleCellClick(row, column);
                });
                grid_->addWidget(cell, row, column);
            }
        }
        const bool wordGame = activeGame_ == GameKind::Word;
        const bool numericalGame =
            dynamic_cast<TypedGameSession<int>*>(session_.get()) != nullptr;
        wordLabel_->setVisible(wordGame);
        letterBox_->setVisible(wordGame);
        numberLabel_->setVisible(numericalGame);
        numberBox_->setVisible(numericalGame);
        optionsCard_->setVisible(wordGame || numericalGame);
    }

    void scheduleComputerMove() {
        if (!session_ || session_->isOver() || session_->isHumanTurn()) {
            return;
        }
        QTimer::singleShot(180, this, [this] {
            if (!session_ || session_->isOver() || session_->isHumanTurn()) {
                return;
            }
            if (!session_->stepComputer()) {
                turnLabel_->setText(QStringLiteral("Computer could not find a legal move."));
                return;
            }
            selectedOrigin_.reset();
            updateBoard();
            scheduleComputerMove();
        });
    }

    QComboBox* gameBox_ = nullptr;
    QLineEdit* nameBoxes_[2] = {};
    QComboBox* typeBoxes_[2] = {};
    QPushButton* playButton_ = nullptr;
    QLabel* gameLabel_ = nullptr;
    QLabel* turnLabel_ = nullptr;
    QLabel* scoreLabel_ = nullptr;
    QLabel* instructionLabel_ = nullptr;
    QLabel* wordLabel_ = nullptr;
    QLabel* numberLabel_ = nullptr;
    QFrame* optionsCard_ = nullptr;
    QWidget* gridWidget_ = nullptr;
    QGridLayout* grid_ = nullptr;
    QComboBox* letterBox_ = nullptr;
    QComboBox* numberBox_ = nullptr;
    std::unique_ptr<GameSession> session_;
    std::optional<std::pair<int, int>> selectedOrigin_;
    GameKind activeGame_ = GameKind::XO;
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    if (!QDir::setCurrent(QCoreApplication::applicationDirPath())) {
        QMessageBox::critical(nullptr, QStringLiteral("BoardGames"),
            QStringLiteral("Could not switch to the application folder."));
        return 1;
    }
    BoardGamesWindow window;
    window.show();
    return app.exec();
}
