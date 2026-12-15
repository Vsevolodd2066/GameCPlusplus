#define NOMINMAX

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <limits>
#include <iomanip>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#endif

const int BOARD_SIZE = 7;
const int START_ROW_P1 = 0;
const int START_ROW_P2 = 6;
const int START_COL = 3;

const std::string SAVE_FILE = "isolation_save.txt";
const std::string SCORES_FILE = "isolation_scores.txt";
const int MAX_TOP_SCORES = 10;

// ANSI
namespace Color {
    const std::string Reset = "\033[0m";
    const std::string Bold = "\033[1m";
    const std::string Red = "\033[31m";
    const std::string Green = "\033[32m";
    const std::string Yellow = "\033[33m";
    const std::string Blue = "\033[34m";
    const std::string Magenta = "\033[35m";
    const std::string Cyan = "\033[36m";
    const std::string White = "\033[37m";
    const std::string BgBlue = "\033[44m";
    const std::string BgGreen = "\033[42m";
}

struct Position {
    int row = -1;
    int col = -1;

    bool isValid() const {
        return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
    }

    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

struct ScoreEntry {
    std::string playerName;
    int moves = 0;
    std::string date;
};

class Board {
public:
    Board() {
        reset();
    }

    void reset() {
        tiles.assign(BOARD_SIZE, std::vector<bool>(BOARD_SIZE, true));
        playerPos[0] = { START_ROW_P1, START_COL };
        playerPos[1] = { START_ROW_P2, START_COL };
    }

    bool hasTile(int r, int c) const {
        if (r < 0 || r >= BOARD_SIZE || c < 0 || c >= BOARD_SIZE) return false;
        return tiles[r][c];
    }

    bool isOccupied(int r, int c) const {
        return (playerPos[0].row == r && playerPos[0].col == c) ||
            (playerPos[1].row == r && playerPos[1].col == c);
    }

    Position getPlayerPosition(int playerIndex) const {
        return playerPos[playerIndex];
    }

    void setPlayerPosition(int playerIndex, Position pos) {
        playerPos[playerIndex] = pos;
    }

    void removeTile(int r, int c) {
        if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE) {
            tiles[r][c] = false;
        }
    }

    bool isFreeTile(int r, int c) const {
        return hasTile(r, c) && !isOccupied(r, c);
    }

    bool canMove(int playerIndex) const {
        Position pos = playerPos[playerIndex];
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue; 
                int nr = pos.row + dr;
                int nc = pos.col + dc;
                if (isFreeTile(nr, nc)) {
                    return true;
                }
            }
        }
        return false;
    }

    void print(const std::string& name1, const std::string& name2) const {
        std::cout << "\n   ";
        for (int c = 0; c < BOARD_SIZE; ++c) {
            std::cout << " " << c << " ";
        }
        std::cout << "\n";

        for (int r = 0; r < BOARD_SIZE; ++r) {
            std::cout << " " << r << " ";
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (playerPos[0].row == r && playerPos[0].col == c) {
                    std::cout << Color::BgBlue << Color::Bold << " 1 " << Color::Reset;
                }
                else if (playerPos[1].row == r && playerPos[1].col == c) {
                    std::cout << Color::BgGreen << Color::Bold << " 2 " << Color::Reset;
                }
                else if (tiles[r][c]) {
                    std::cout << Color::Yellow << " # " << Color::Reset;
                }
                else {
                    std::cout << " . ";
                }
            }
            std::cout << "\n";
        }
        std::cout << "\n"
            << Color::Blue << "1 = " << name1 << Color::Reset << "   "
            << Color::Green << "2 = " << name2 << Color::Reset << "\n"
            << Color::Yellow << "# = tile" << Color::Reset
            << "   . = empty\n";
    }

    void save(std::ostream& out) const {
        for (int r = 0; r < BOARD_SIZE; ++r) {
            for (int c = 0; c < BOARD_SIZE; ++c) {
                out << (tiles[r][c] ? '1' : '0');
            }
            out << "\n";
        }
        out << playerPos[0].row << " " << playerPos[0].col << "\n";
        out << playerPos[1].row << " " << playerPos[1].col << "\n";
    }

    bool load(std::istream& in) {
        for (int r = 0; r < BOARD_SIZE; ++r) {
            std::string line;
            if (!std::getline(in, line) || (int)line.size() < BOARD_SIZE) return false;
            for (int c = 0; c < BOARD_SIZE; ++c) {
                tiles[r][c] = (line[c] == '1');
            }
        }
        if (!(in >> playerPos[0].row >> playerPos[0].col)) return false;
        if (!(in >> playerPos[1].row >> playerPos[1].col)) return false;
        return true;
    }

private:
    std::vector<std::vector<bool>> tiles;
    Position playerPos[2];
};

class Game {
public:
    Game() : currentPlayer(0), moveCount(0), gameOver(false), winner(-1) {}

    void setPlayerNames(const std::string& n1, const std::string& n2) {
        playerNames[0] = n1;
        playerNames[1] = n2;
    }

    const std::string& getPlayerName(int index) const {
        return playerNames[index];
    }

    int getCurrentPlayer() const { return currentPlayer; }
    int getMoveCount() const { return moveCount; }
    bool isGameOver() const { return gameOver; }
    int getWinner() const { return winner; }

    void startNewGame() {
        board.reset();
        currentPlayer = 0;
        moveCount = 0;
        gameOver = false;
        winner = -1;
    }

    void printBoard() const {
        board.print(playerNames[0], playerNames[1]);
    }

    bool tryMove(int toRow, int toCol) {
        if (gameOver) return false;

        Position from = board.getPlayerPosition(currentPlayer);
        int dr = std::abs(toRow - from.row);
        int dc = std::abs(toCol - from.col);

        if (dr > 1 || dc > 1 || (dr == 0 && dc == 0)) {
            std::cout << Color::Red << "You can only move to an adjacent square (including diagonals)!\n" << Color::Reset;
            return false;
        }

        if (!board.isFreeTile(toRow, toCol)) {
            std::cout << Color::Red << "Invalid move: no tile or square is occupied!\n" << Color::Reset;
            return false;
        }

        board.setPlayerPosition(currentPlayer, { toRow, toCol });
        return true;
    }

    bool tryRemove(int r, int c) {
        if (gameOver) return false;

        if (!board.isFreeTile(r, c)) {
            std::cout << Color::Red << "Cannot remove this tile (missing or occupied)!\n" << Color::Reset;
            return false;
        }

        board.removeTile(r, c);
        ++moveCount;

        int next = 1 - currentPlayer;
        if (!board.canMove(next)) {
            gameOver = true;
            winner = currentPlayer;
        }
        else {
            currentPlayer = next;
        }
        return true;
    }

    bool canCurrentPlayerMove() const {
        return board.canMove(currentPlayer);
    }

    bool saveToFile(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file) return false;

        file << playerNames[0] << "\n" << playerNames[1] << "\n";
        file << currentPlayer << " " << moveCount << " " << (gameOver ? 1 : 0) << " " << winner << "\n";
        board.save(file);
        return true;
    }

    bool loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file) return false;

        std::string n1, n2;
        if (!std::getline(file, n1) || !std::getline(file, n2)) return false;
        playerNames[0] = n1;
        playerNames[1] = n2;

        int overFlag;
        if (!(file >> currentPlayer >> moveCount >> overFlag >> winner)) return false;
        gameOver = (overFlag != 0);

        std::string dummy;
        std::getline(file, dummy);

        if (!board.load(file)) return false;
        return true;
    }

private:
    Board board;
    std::string playerNames[2];
    int currentPlayer;
    int moveCount;
    bool gameOver;
    int winner;
};

std::vector<ScoreEntry> loadScores() {
    std::vector<ScoreEntry> scores;
    std::ifstream file(SCORES_FILE);
    if (!file) return scores;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        ScoreEntry e;
        if (iss >> e.playerName >> e.moves) {
            std::getline(iss, e.date);
            if (!e.date.empty() && e.date[0] == ' ') e.date.erase(0, 1);
            scores.push_back(e);
        }
    }
    return scores;
}

void saveScores(const std::vector<ScoreEntry>& scores) {
    std::ofstream file(SCORES_FILE);
    for (const auto& e : scores) {
        file << e.playerName << " " << e.moves << " " << e.date << "\n";
    }
}

std::string getCurrentDateTime() {
    std::time_t now = std::time(nullptr);
    std::tm timeinfo{};

#ifdef _WIN32
    localtime_s(&timeinfo, &now);
#else
    localtime_r(&now, &timeinfo);
#endif

    char buf[64];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &timeinfo);
    return std::string(buf);
}

void addScore(const std::string& name, int moves) {
    auto scores = loadScores();
    scores.push_back({ name, moves, getCurrentDateTime() });

    std::sort(scores.begin(), scores.end(),
        [](const ScoreEntry& a, const ScoreEntry& b) {
            return a.moves < b.moves;
        });

    if ((int)scores.size() > MAX_TOP_SCORES) {
        scores.resize(MAX_TOP_SCORES);
    }
    saveScores(scores);
}

void printTopScores() {
    auto scores = loadScores();
    std::cout << "\n" << Color::Cyan << Color::Bold << "=== TOP SCORES ===\n" << Color::Reset;
    if (scores.empty()) {
        std::cout << "No scores yet.\n";
        return;
    }
    std::cout << std::left
        << std::setw(4) << "#"
        << std::setw(20) << "Player"
        << std::setw(10) << "Moves"
        << "Date\n";
    std::cout << std::string(50, '-') << "\n";
    for (size_t i = 0; i < scores.size(); ++i) {
        std::cout << std::setw(4) << (i + 1)
            << std::setw(20) << scores[i].playerName
            << std::setw(10) << scores[i].moves
            << scores[i].date << "\n";
    }
}

void clearInput() {
    std::cin.clear();
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            clearInput();
            return value;
        }
        std::cout << Color::Red << "Invalid input. Enter a number from "
            << minVal << " to " << maxVal << ".\n" << Color::Reset;
        clearInput();
    }
}

std::string readLine(const std::string& prompt) {
    std::string line;
    std::cout << prompt;
    std::getline(std::cin, line);
    return line;
}

void playGame(Game& game) {
    while (!game.isGameOver()) {
        system("cls");
        std::cout << Color::Bold << "=== ISOLATION ===\n" << Color::Reset;
        std::cout << "Turn: " << Color::Cyan << game.getPlayerName(game.getCurrentPlayer())
            << Color::Reset << " (Player " << (game.getCurrentPlayer() + 1) << ")\n";
        std::cout << "Moves made: " << game.getMoveCount() << "\n";
        game.printBoard();

        if (!game.canCurrentPlayerMove()) {
            break;
        }

        std::cout << "\n" << Color::Yellow
            << "Enter move coordinates (row col) or 'q' to quit to menu:\n"
            << Color::Reset;

        std::string input = readLine("> ");
        if (input == "q" || input == "Q") {
            if (game.saveToFile(SAVE_FILE)) {
                std::cout << Color::Green << "Game saved to " << SAVE_FILE << "\n" << Color::Reset;
            }
            std::cout << "Returning to main menu...\n";
            std::cout << "Press Enter...";
            readLine("");
            return;
        }

        std::istringstream iss(input);
        int toRow, toCol;
        if (!(iss >> toRow >> toCol)) {
            std::cout << Color::Red << "Invalid format. Example: 3 4\n" << Color::Reset;
            std::cout << "Press Enter...";
            readLine("");
            continue;
        }

        if (!game.tryMove(toRow, toCol)) {
            std::cout << "Press Enter...";
            readLine("");
            continue;
        }

        // Remove a tile
        system("cls");
        std::cout << Color::Bold << "=== ISOLATION ===\n" << Color::Reset;
        std::cout << "Turn: " << Color::Cyan << game.getPlayerName(game.getCurrentPlayer())
            << Color::Reset << " - choose a tile to remove\n";
        game.printBoard();

        while (true) {
            std::cout << Color::Yellow
                << "Enter coordinates of the tile to remove (row col) or 'q':\n"
                << Color::Reset;
            input = readLine("> ");
            if (input == "q" || input == "Q") {
                if (game.saveToFile(SAVE_FILE)) {
                    std::cout << Color::Green << "Game saved.\n" << Color::Reset;
                }
                std::cout << "Returning to main menu...\n";
                std::cout << "Press Enter...";
                readLine("");
                return;
            }

            std::istringstream iss2(input);
            int r, c;
            if (!(iss2 >> r >> c)) {
                std::cout << Color::Red << "Invalid format.\n" << Color::Reset;
                continue;
            }

            if (game.tryRemove(r, c)) {
                break;
            }
        }
    }

    // Game over
    system("cls");
    game.printBoard();
    std::cout << "\n" << Color::Green << Color::Bold
        << "Winner: " << game.getPlayerName(game.getWinner())
        << " in " << game.getMoveCount() << " moves!\n"
        << Color::Reset;

    addScore(game.getPlayerName(game.getWinner()), game.getMoveCount());
    std::cout << "Score saved to top list.\n";
    std::cout << "Press Enter to return to menu...";
    readLine("");
}

void showMainMenu() {
    std::cout << "\n" << Color::Cyan << Color::Bold
        << "+----------------------------------+\n"
        << "|         ISOLATION (Isola)        |\n"
        << "+----------------------------------+\n"
        << Color::Reset;
    std::cout << "1. New Game\n";
    std::cout << "2. Load Game\n";
    std::cout << "3. Top Scores\n";
    std::cout << "4. Rules\n";
    std::cout << "5. Exit\n";
}

void showRules() {
    std::cout << "\n" << Color::Bold << "=== GAME RULES ===\n" << Color::Reset;
    std::cout <<
        "Board size: 7x7. Each player has one pawn.\n"
        "Starting positions: Player 1 - top (0,3), Player 2 - bottom (6,3).\n\n"
        "A turn consists of two actions:\n"
        "1. Move your pawn to an adjacent square\n"
        "   (including diagonals - like a king in chess)\n"
        "   that has a tile and is not occupied by the opponent.\n"
        "2. Remove any free tile from the board.\n\n"
        "The player who cannot make a move loses.\n"
        "The goal is to isolate the opponent's pawn.\n";
}

void enableAnsiColors() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= 0x0004; 
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

int main() {
    enableAnsiColors();

    Game game;
    std::string name1 = "Player1";
    std::string name2 = "Player2";

    while (true) {
        system("cls");
        showMainMenu();
        int choice = readInt("Choose an option: ", 1, 5);

        if (choice == 1) {
            std::cout << "\nEnter name for Player 1: ";
            name1 = readLine("");
            if (name1.empty()) name1 = "Player1";

            std::cout << "Enter name for Player 2: ";
            name2 = readLine("");
            if (name2.empty()) name2 = "Player2";

            game.setPlayerNames(name1, name2);
            game.startNewGame();
            playGame(game);
        }
        else if (choice == 2) {
            if (game.loadFromFile(SAVE_FILE)) {
                std::cout << Color::Green << "Game loaded successfully!\n" << Color::Reset;
                std::cout << "Press Enter...";
                readLine("");
                playGame(game);
            }
            else {
                std::cout << Color::Red << "Failed to load save file (" << SAVE_FILE << ").\n" << Color::Reset;
                std::cout << "Press Enter...";
                readLine("");
            }
        }
        else if (choice == 3) {
            printTopScores();
            std::cout << "\nPress Enter...";
            readLine("");
        }
        else if (choice == 4) {
            showRules();
            std::cout << "\nPress Enter...";
            readLine("");
        }
        else if (choice == 5) {
            std::cout << Color::Cyan << "Goodbye!\n" << Color::Reset;
            break;
        }
    }

    return 0;
}