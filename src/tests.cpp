#include <cstdlib>
#include <iostream>
#include <set>
#include "tetris.hpp"
void check(bool condition,const char* description) {
    if (!condition) { std::cerr<<"FAIL: "<<description<<'\n';std::exit(1); }
}
int main() {
    using namespace tetris;
    {
        Game g(42);std::set<int> first,second;
        for (int i=0;i<14;++i) { (i<7?first:second).insert(g.piece.type);g.spawn(); }
        check(first.size()==7 && second.size()==7,"seven-bag contains every tetromino");
    }
    {
        Game g(42);g.spawn(O);while (g.move(-1)) {}
        check(g.piece.x==0 && !g.move(-1),"left wall collision");
        const int distance=g.ghostY()-g.piece.y;
        g.hardDrop();check(g.score==distance*2,"hard drop points");
        check(g.board[19][0]==O && g.board[18][1]==O,"floor placement");
        g.spawn(O);while (g.move(1)) {}
        check(g.piece.x==8 && !g.move(1),"right wall collision");
    }
    {
        Game g(42);const int initial=g.piece.type;
        check(g.hold() && g.held==initial,"initial hold");check(!g.hold(),"hold once per piece");g.hardDrop();
        check(g.hold() && g.piece.type==initial,"hold swap after lock");
        check(g.piece.cells==makePiece(initial).cells,"hold resets rotation");
    }
    {
        Game g(42);
        for (int y=16;y<20;++y) { g.board[y].fill(J);g.board[y][4]=Empty; }
        g.spawn(I);g.rotate();g.piece.x=2;g.piece.y=16;
        check(g.valid(g.piece),"four-line setup is valid");
        check(g.lock()==4 && g.lines==4 && g.score==800,"four-line clear score");
        for (const auto& row:g.board) for (int cell:row) check(cell==Empty,"four-line board cleared");
    }
    {
        Game g(42);g.lines=9;const double before=g.interval();
        g.board[19].fill(J);g.board[19][0]=g.board[19][1]=Empty;
        g.spawn(O);g.piece.x=0;g.piece.y=18;
        check(g.lock()==1 && g.level()==2,"level increases after ten lines");
        check(g.score==100 && g.interval()<before,"score uses current level and speed increases");
        check(g.board[19][0]==O && g.board[19][1]==O,"remaining rows fall after line clear");
    }
    {
        Game g(42);g.spawn(T);const Matrix original=g.piece.cells;
        for (int i=0;i<4;++i) check(g.rotate(),"rotation succeeds");
        check(g.piece.cells==original,"four rotations return to original");
        g.rotate();g.rotate(-1);check(g.piece.cells==original,"counterclockwise rotation");
        g.spawn(I);g.rotate();while (g.move(-1)) {}
        check(g.rotate() && g.valid(g.piece),"wall kick rotation");
        g.spawn(T);g.piece.y=g.ghostY();check(g.rotate() && g.valid(g.piece),"floor kick rotation");
    }
    {
        Game g(42);g.board[0].fill(O);g.spawn(O);check(g.over,"blocked spawn ends game");
        g.reset();g.spawn(O);g.piece.y=-1;g.lock();check(g.over,"above-board lock ends game");
        g.reset();check(!g.over && g.score==0 && g.lines==0 && !g.holdUsed && g.held==Empty,"reset clears run");
    }
    {
        Game g(42);
        for (int n=0;n<2;++n) {
            g.board={};g.board[19].fill(J);g.board[19][0]=g.board[19][1]=Empty;
            g.spawn(O);g.piece.x=0;g.piece.y=18;g.lock();
        }
        check(g.score==250 && g.combo==1,"consecutive clears award combo points");
        g.hardDrop();check(g.combo==-1,"empty lock resets combo");
    }
    {
        Game g(77);std::mt19937 random(123);
        for (int n=0;n<5000;++n) {
            if (g.over) g.reset();
            switch (random()%6) {
            case 0:g.move(-1);break;case 1:g.move(1);break;
            case 2:g.rotate();break;case 3:g.rotate(-1);break;
            case 4:g.hold();break;default:g.hardDrop();break;
            }
            if (!g.over) check(g.valid(g.piece),"active piece stays valid during mixed play");
            for (const auto& row:g.board) for (int cell:row) check(cell>=Empty && cell<=Z,"board cell range");
            for (int type:g.next) check(type>=I && type<=Z,"preview piece range");
        }
    }
    std::cout<<"All 9 C++ test groups passed.\n";
}
