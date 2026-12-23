#pragma once
#include <algorithm>
#include <array>
#include <random>

namespace tetris {
constexpr int Width = 10, Height = 20;
using Matrix = std::array<std::array<int, 4>, 4>;
using Board = std::array<std::array<int, Width>, Height>;
enum Type { Empty, I, J, L, O, S, T, Z };
struct Piece {
    int type = Empty;
    Matrix cells{};
    int size = 3, x = 3, y = -1;
};
inline Piece makePiece(int type) {
    Piece p;
    p.type = type;
    switch (type) {
    case I: p.size = 4; p.cells[1] = {1,1,1,1}; break;
    case J: p.cells[0] = {1,0,0,0}; p.cells[1] = {1,1,1,0}; break;
    case L: p.cells[0] = {0,0,1,0}; p.cells[1] = {1,1,1,0}; break;
    case O: p.size = 2; p.cells[0] = {1,1,0,0}; p.cells[1] = {1,1,0,0}; break;
    case S: p.cells[0] = {0,1,1,0}; p.cells[1] = {1,1,0,0}; break;
    case T: p.cells[0] = {0,1,0,0}; p.cells[1] = {1,1,1,0}; break;
    case Z: p.cells[0] = {1,1,0,0}; p.cells[1] = {0,1,1,0}; break;
    default: break;
    }
    p.x = (Width-p.size)/2;
    return p;
}
class Game {
    std::mt19937 random_;
    std::array<int,7> bag_{};
    int bagIndex_ = 7;
    int takeFromBag() {
        if (bagIndex_ == 7) {
            bag_ = {I,J,L,O,S,T,Z};
            std::shuffle(bag_.begin(),bag_.end(),random_);
            bagIndex_ = 0;
        }
        return bag_[bagIndex_++];
    }
public:
    Board board{};
    Piece piece;
    std::array<int,5> next{};
    int held = Empty, score = 0, lines = 0, combo = -1;
    bool holdUsed = false, over = false;
    explicit Game(unsigned seed = std::random_device{}()) : random_(seed) { reset(); }
    void reset() {
        board = {}; score = lines = 0; combo = -1;
        held = Empty; holdUsed = over = false; bagIndex_ = 7;
        for (int& type : next) type = takeFromBag();
        spawn();
    }
    int level() const { return lines/10+1; }
    double interval() const {
        double speed = 850;
        for (int n = 1; n < level() && speed > 65; ++n) speed *= .8;
        return std::max(65.0,speed);
    }
    bool valid(const Piece& p) const {
        for (int y = 0; y < p.size; ++y)
            for (int x = 0; x < p.size; ++x) {
                if (!p.cells[y][x]) continue;
                const int bx = p.x+x, by = p.y+y;
                if (bx < 0 || bx >= Width || by >= Height) return false;
                if (by >= 0 && board[by][bx]) return false;
            }
        return true;
    }
    void spawn(int type = Empty) {
        if (type == Empty) {
            type = next.front();
            for (int n = 0; n < 4; ++n) next[n] = next[n+1];
            next.back() = takeFromBag();
        }
        piece = makePiece(type);
        if (!valid(piece)) over = true;
    }
    bool move(int dx, int dy = 0) {
        if (over) return false;
        Piece candidate = piece; candidate.x += dx; candidate.y += dy;
        if (!valid(candidate)) return false;
        piece = candidate; return true;
    }
    bool rotate(int direction = 1) {
        if (over || piece.type == O) return false;
        Piece rotated = piece;
        for (int y = 0; y < piece.size; ++y)
            for (int x = 0; x < piece.size; ++x)
                rotated.cells[y][x] = direction > 0
                    ? piece.cells[piece.size-1-x][y] : piece.cells[x][piece.size-1-y];
        constexpr int kicks[][2] = {{0,0},{-1,0},{1,0},{-2,0},{2,0},{0,-1},{-1,-1},{1,-1},{0,-2}};
        for (const auto& offset : kicks) {
            Piece candidate = rotated; candidate.x += offset[0]; candidate.y += offset[1];
            if (valid(candidate)) { piece = candidate; return true; }
        }
        return false;
    }
    int ghostY() const {
        Piece candidate = piece;
        while (true) { ++candidate.y; if (!valid(candidate)) return candidate.y-1; }
    }
    bool grounded() const { Piece candidate = piece; ++candidate.y; return !valid(candidate); }
    bool hold() {
        if (over || holdUsed) return false;
        const int previous = held; held = piece.type;
        spawn(previous); holdUsed = true; return true;
    }
    int lock() {
        if (over) return 0;
        for (int y = 0; y < piece.size; ++y)
            for (int x = 0; x < piece.size; ++x)
                if (piece.cells[y][x] && piece.y+y < 0) { over = true; return 0; }
        for (int y = 0; y < piece.size; ++y)
            for (int x = 0; x < piece.size; ++x)
                if (piece.cells[y][x]) board[piece.y+y][piece.x+x] = piece.type;
        int writeRow = Height-1, cleared = 0;
        for (int y = Height-1; y >= 0; --y) {
            if (std::all_of(board[y].begin(),board[y].end(),[](int cell) { return cell != Empty; })) ++cleared;
            else board[writeRow--] = board[y];
        }
        while (writeRow >= 0) board[writeRow--].fill(Empty);
        constexpr int rewards[] = {0,100,300,500,800};
        combo = cleared ? combo+1 : -1;
        score += rewards[cleared]*level() + (cleared ? combo*50*level() : 0);
        lines += cleared; holdUsed = false; spawn(); return cleared;
    }
    int hardDrop() {
        if (over) return 0;
        const int destination = ghostY(); score += 2*(destination-piece.y);
        piece.y = destination; return lock();
    }
};
} // namespace tetris
