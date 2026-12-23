#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include "tetris.hpp"

namespace {
constexpr int CanvasWidth=920, CanvasHeight=900, BoardX=300, BoardY=175, Cell=28;
constexpr COLORREF Background=RGB(16,16,22), Panel=RGB(25,25,34), Border=RGB(47,46,59);
constexpr COLORREF Text=RGB(241,240,246), Muted=RGB(147,145,159), Lime=RGB(210,255,128);
constexpr std::array<COLORREF,8> Colors={Background,RGB(102,217,232),RGB(125,155,255),
    RGB(255,174,115),RGB(235,213,117),RGB(180,231,131),RGB(186,148,237),RGB(238,131,153)};
enum class State { Ready, Playing, Paused, Over };
enum class Action { Left, Right, Down, Rotate, Counter, Hold, Drop };
tetris::Game game;
State state=State::Ready;
int best=0, lockResets=0;
double gravity=0, lockTime=0, elapsed=0, toastTime=0;
bool sound=false, confirmRestart=false;
std::wstring toast;
std::filesystem::path scorePath;
auto previousTick=std::chrono::steady_clock::now();
struct Repeat { bool held=false; double remaining=0; };
std::array<Repeat,3> repeat;
RECT playButton{335,486,545,534}, pauseButton{540,140,580,175};
RECT restartButton{390,824,530,864}, soundButton{755,25,875,61};

std::wstring number(int value,int digits=0) {
    std::wostringstream out; out<<std::setfill(L'0')<<std::setw(digits)<<value; return out.str();
}
void saveBest() {
    if (game.score<=best) return;
    best=game.score;
    if (!scorePath.empty()) { std::ofstream file(scorePath); if (file) file<<best; }
}
void loadBest() {
    PWSTR folder=nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&folder))) {
        std::error_code error;
        const auto directory=std::filesystem::path(folder)/L"AfterHoursTetris";
        CoTaskMemFree(folder);
        std::filesystem::create_directories(directory,error);
        if (!error) {
            scorePath=directory/L"best.txt";
            std::ifstream file(scorePath);
            if (!(file>>best) || best<0) best=0;
        }
    }
}
void clearInput() { repeat={}; }
void start() {
    game.reset(); state=State::Playing; gravity=lockTime=elapsed=toastTime=0;
    lockResets=0; confirmRestart=false; clearInput(); previousTick=std::chrono::steady_clock::now();
}
void togglePause() {
    if (state==State::Playing) { state=State::Paused; clearInput(); }
    else if (state==State::Paused) { state=State::Playing; confirmRestart=false; }
}
void afterLock(int cleared) {
    gravity=lockTime=0; lockResets=0;
    if (cleared) {
        constexpr const wchar_t* messages[]={L"",L"SINGLE",L"DOUBLE",L"TRIPLE",L"TETRIS!"};
        toast=messages[cleared]; toastTime=850;
        if (sound) MessageBeep(MB_OK);
    }
    saveBest();
    if (game.over) { state=State::Over; clearInput(); }
}
void action(Action input) {
    if (state!=State::Playing) return;
    bool moved=false;
    switch (input) {
    case Action::Left: moved=game.move(-1); break;
    case Action::Right: moved=game.move(1); break;
    case Action::Down: if (game.move(0,1)) { ++game.score; gravity=0; } break;
    case Action::Rotate: moved=game.rotate(); break;
    case Action::Counter: moved=game.rotate(-1); break;
    case Action::Drop: afterLock(game.hardDrop()); break;
    case Action::Hold:
        if (game.hold()) { gravity=lockTime=0; lockResets=0; if (game.over) afterLock(0); }
        break;
    }
    if (moved && lockTime>0 && lockResets<15) { lockTime=0; ++lockResets; }
    saveBest();
}
void tick() {
    const auto now=std::chrono::steady_clock::now();
    const double delta=std::min(50.0,std::chrono::duration<double,std::milli>(now-previousTick).count());
    previousTick=now;
    if (state!=State::Playing) return;
    elapsed+=delta; gravity+=delta; toastTime=std::max(0.0,toastTime-delta);
    constexpr Action actions[]={Action::Left,Action::Right,Action::Down};
    for (int n=0;n<3;++n) {
        if (!repeat[n].held) continue;
        repeat[n].remaining-=delta;
        if (repeat[n].remaining<=0) { action(actions[n]); repeat[n].remaining+=n==2?35:50; }
    }
    if (gravity>=game.interval()) { game.move(0,1); gravity=0; }
    if (game.grounded()) { lockTime+=delta; if (lockTime>=450) afterLock(game.lock()); }
    else lockTime=0;
}
void fill(HDC dc,RECT r,COLORREF color) {
    HBRUSH brush=CreateSolidBrush(color); FillRect(dc,&r,brush); DeleteObject(brush);
}
void line(HDC dc,int x1,int y1,int x2,int y2,COLORREF color) {
    HPEN pen=CreatePen(PS_SOLID,1,color); HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x1,y1,nullptr); LineTo(dc,x2,y2); SelectObject(dc,old); DeleteObject(pen);
}
void box(HDC dc,RECT r,COLORREF color,COLORREF outline=Border) {
    HBRUSH brush=CreateSolidBrush(color); HPEN pen=CreatePen(PS_SOLID,1,outline);
    HGDIOBJ oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,10,10);
    SelectObject(dc,oldBrush); SelectObject(dc,oldPen); DeleteObject(brush); DeleteObject(pen);
}
void text(HDC dc,const std::wstring& value,RECT r,int size=15,COLORREF color=Text,
          int weight=FW_NORMAL,UINT align=DT_LEFT) {
    HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ old=SelectObject(dc,font); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    DrawTextW(dc,value.c_str(),static_cast<int>(value.size()),&r,align|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,old); DeleteObject(font);
}
void block(HDC dc,int x,int y,int type,int unit,bool ghost=false) {
    RECT r{x+2,y+2,x+unit-2,y+unit-2};
    if (ghost) { HBRUSH brush=CreateSolidBrush(Colors[type]); FrameRect(dc,&r,brush); DeleteObject(brush); }
    else { fill(dc,r,Colors[type]); line(dc,x+3,y+3,x+unit-3,y+3,RGB(230,230,240)); }
}
void piece(HDC dc,const tetris::Piece& p,int y,bool ghost=false) {
    for (int dy=0;dy<p.size;++dy)
        for (int dx=0;dx<p.size;++dx)
            if (p.cells[dy][dx] && y+dy>=0)
                block(dc,BoardX+(p.x+dx)*Cell,BoardY+(y+dy)*Cell,p.type,Cell,ghost);
}
void preview(HDC dc,int type,RECT area,bool dim=false) {
    if (type==tetris::Empty) return;
    const auto p=tetris::makePiece(type);
    int minX=4,maxX=0,minY=4,maxY=0;
    for (int y=0;y<p.size;++y)
        for (int x=0;x<p.size;++x)
            if (p.cells[y][x]) { minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y); }
    constexpr int unit=23;
    const int left=(area.left+area.right-(maxX-minX+1)*unit)/2;
    const int top=(area.top+area.bottom-(maxY-minY+1)*unit)/2;
    for (int y=minY;y<=maxY;++y)
        for (int x=minX;x<=maxX;++x)
            if (p.cells[y][x]) block(dc,left+(x-minX)*unit,top+(y-minY)*unit,type,unit,dim);
}
void render(HDC dc) {
    fill(dc,{0,0,CanvasWidth,CanvasHeight},Background);
    text(dc,L"AFTER HOURS  /  ARCADE",{45,25,400,61},14,Lime,FW_SEMIBOLD);
    text(dc,L"THE CLASSICS, REPLAYED.",{390,25,730,61},11,Muted,FW_NORMAL,DT_CENTER);
    box(dc,soundButton,Panel);text(dc,sound?L"Sound on":L"Sound off",soundButton,13,Text,FW_NORMAL,DT_CENTER);
    line(dc,45,76,875,76,Border);
    text(dc,L"TETRIS",{70,87,400,147},48,Text,FW_BOLD);
    text(dc,L"DROP IN. TUNE OUT.",{610,95,850,140},12,Lime,FW_SEMIBOLD,DT_RIGHT);
    box(dc,{70,175,270,330},Panel);
    text(dc,L"HOLD   /   C",{90,190,250,215},12,Muted,FW_SEMIBOLD);
    preview(dc,game.held,{90,222,250,298},game.holdUsed);
    text(dc,L"Save a piece for later.",{80,295,260,319},12,Muted,FW_NORMAL,DT_CENTER);
    box(dc,{70,352,270,608},Panel);
    text(dc,L"YOUR RUN",{90,366,250,395},12,Muted,FW_SEMIBOLD);
    text(dc,L"SCORE",{90,412,250,434},12,Muted);
    text(dc,number(game.score,6),{90,437,257,480},32,Lime,FW_SEMIBOLD);
    text(dc,L"Level",{90,490,200,516},14,Muted);
    text(dc,number(game.level(),2),{210,490,250,516},19,Text,FW_NORMAL,DT_RIGHT);
    text(dc,L"Lines",{90,526,200,552},14,Muted);
    text(dc,number(game.lines,2),{200,526,250,552},19,Text,FW_NORMAL,DT_RIGHT);
    fill(dc,{90,568,250,571},Border);fill(dc,{90,568,90+(game.lines%10)*16,571},Lime);
    text(dc,number(10-game.lines%10)+L" lines to the next level",{90,578,260,600},11,Muted);
    text(dc,L"PERSONAL BEST",{90,635,270,660},12,Muted);
    text(dc,number(best,6),{90,664,270,704},26);
    box(dc,{610,175,810,548},Panel);
    text(dc,L"UP NEXT   /   05",{630,188,790,214},12,Muted,FW_SEMIBOLD);
    for (int i=0;i<5;++i) preview(dc,game.next[i],{630,224+i*62,790,282+i*62});
    text(dc,L"THE CONTROLS",{615,568,820,598},12,Muted,FW_SEMIBOLD);
    const wchar_t* controls[]={L"Move       Left / Right",L"Rotate      Up / X / Z",L"Soft drop   Down",L"Hard drop  Space",L"Hold         C / Shift",L"Pause       P / Esc"};
    for (int i=0;i<6;++i) text(dc,controls[i],{615,606+i*25,840,631+i*25},14,Muted);
    box(dc,{BoardX-1,139,BoardX+281,771},Panel,RGB(71,66,83));
    const wchar_t* status=state==State::Playing?L"IN THE FLOW":state==State::Paused?L"TAKE YOUR TIME":state==State::Over?L"A GOOD RUN":L"READY WHEN YOU ARE";
    text(dc,status,{BoardX+12,140,BoardX+238,175},10,Lime,FW_SEMIBOLD);
    text(dc,state==State::Paused?L">":L"II",pauseButton,17,Muted,FW_NORMAL,DT_CENTER);
    fill(dc,{BoardX,BoardY,BoardX+280,BoardY+560},RGB(18,18,25));
    for (int x=0;x<=10;++x) line(dc,BoardX+x*Cell,BoardY,BoardX+x*Cell,BoardY+560,RGB(28,28,37));
    for (int y=0;y<=20;++y) line(dc,BoardX,BoardY+y*Cell,BoardX+280,BoardY+y*Cell,RGB(28,28,37));
    for (int y=0;y<20;++y)
        for (int x=0;x<10;++x)
            if (game.board[y][x]) block(dc,BoardX+x*Cell,BoardY+y*Cell,game.board[y][x],Cell);
    if (state==State::Playing) { piece(dc,game.piece,game.ghostY(),true);piece(dc,game.piece,game.piece.y); }
    text(dc,L"10 x 20 POSSIBILITIES",{BoardX+10,736,BoardX+210,770},10,Muted);
    const int seconds=static_cast<int>(elapsed/1000);
    text(dc,number(seconds/60,2)+L":"+number(seconds%60,2),{BoardX+210,736,BoardX+270,770},11,Muted,FW_NORMAL,DT_RIGHT);
    if (state!=State::Playing) {
        fill(dc,{BoardX+1,BoardY+1,BoardX+279,BoardY+559},RGB(18,18,25));
        text(dc,L"+",{BoardX,270,BoardX+280,325},50,Lime,FW_LIGHT,DT_CENTER);
        text(dc,state==State::Ready?L"FIND YOUR FLOW":state==State::Paused?L"TAKE A BREATHER":L"A FRESH START",{BoardX,340,BoardX+280,370},11,Lime,FW_SEMIBOLD,DT_CENTER);
        text(dc,state==State::Ready?L"Make room for play.":state==State::Paused?L"Catch your breath.":L"Another round?",{BoardX,380,BoardX+280,425},27,Text,FW_SEMIBOLD,DT_CENTER);
        const auto copy=state==State::Over?L"You scored "+number(game.score)+L" points.":state==State::Paused?L"Your blocks will be right here.":L"Stack blocks. Clear lines. Find focus.";
        text(dc,copy,{BoardX+5,434,BoardX+275,465},13,Muted,FW_NORMAL,DT_CENTER);
        box(dc,playButton,Lime,Lime);
        text(dc,state==State::Ready?L"Let's play":state==State::Paused?L"Keep playing":L"Play again",playButton,16,Background,FW_SEMIBOLD,DT_CENTER);
        text(dc,L"or press Enter",{BoardX,548,BoardX+280,580},12,Muted,FW_NORMAL,DT_CENTER);
    } else if (toastTime>0) text(dc,toast,{BoardX,370,BoardX+280,425},32,Lime,FW_BOLD,DT_CENTER);
    line(dc,70,810,850,810,Border);
    text(dc,L"LESS SCROLLING. MORE FALLING.",{70,824,390,864},10,Muted);
    text(dc,confirmRestart?L"Confirm restart":L"Restart run",restartButton,14,Text,FW_NORMAL,DT_CENTER);
    text(dc,L"BUILT IN C++",{600,824,850,864},11,Muted,FW_NORMAL,DT_RIGHT);
}
struct Viewport { double scale; int x,y; };
Viewport viewport(HWND window) {
    RECT client{};GetClientRect(window,&client);
    const double scale=std::max(.01,std::min(client.right/double(CanvasWidth),client.bottom/double(CanvasHeight)));
    return {scale,static_cast<int>((client.right-CanvasWidth*scale)/2),static_cast<int>((client.bottom-CanvasHeight*scale)/2)};
}
void paint(HWND window) {
    PAINTSTRUCT ps{};HDC screen=BeginPaint(window,&ps),dc=CreateCompatibleDC(screen);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,CanvasWidth,CanvasHeight);HGDIOBJ old=SelectObject(dc,bitmap);
    render(dc);
    RECT client{};GetClientRect(window,&client);fill(screen,client,Background);
    const auto view=viewport(window);SetStretchBltMode(screen,HALFTONE);SetBrushOrgEx(screen,0,0,nullptr);
    StretchBlt(screen,view.x,view.y,static_cast<int>(CanvasWidth*view.scale),static_cast<int>(CanvasHeight*view.scale),dc,0,0,CanvasWidth,CanvasHeight,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);EndPaint(window,&ps);
}
void click(HWND window,int x,int y) {
    const auto view=viewport(window);
    POINT point{static_cast<LONG>((x-view.x)/view.scale),static_cast<LONG>((y-view.y)/view.scale)};
    if (PtInRect(&soundButton,point)) sound=!sound;
    else if (PtInRect(&pauseButton,point)) togglePause();
    else if (state!=State::Playing && PtInRect(&playButton,point)) { if (state==State::Paused) togglePause();else start(); }
    else if (PtInRect(&restartButton,point)) {
        if ((state==State::Playing || state==State::Paused) && !confirmRestart) {
            if (state==State::Playing) togglePause();confirmRestart=true;
        } else start();
    }
    InvalidateRect(window,nullptr,FALSE);
}
LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    switch (message) {
    case WM_CREATE: if (!SetTimer(window,1,16,nullptr)) return -1;return 0;
    case WM_TIMER: tick();InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_PAINT: paint(window);return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(lparam)->ptMinTrackSize={560,580};return 0;
    case WM_LBUTTONDOWN: click(window,GET_X_LPARAM(lparam),GET_Y_LPARAM(lparam));return 0;
    case WM_ACTIVATEAPP: if (!wparam && state==State::Playing) togglePause();return 0;
    case WM_KEYUP:
        if (wparam==VK_LEFT) repeat[0].held=false;
        if (wparam==VK_RIGHT) repeat[1].held=false;
        if (wparam==VK_DOWN) repeat[2].held=false;
        return 0;
    case WM_KEYDOWN:
        if (lparam & (1LL<<30)) return 0;
        if (wparam==VK_RETURN) { if (state==State::Paused) togglePause();else if (state!=State::Playing) start(); }
        else if (wparam=='P' || wparam==VK_ESCAPE) togglePause();
        else if (state==State::Playing) {
            if (wparam==VK_LEFT) { action(Action::Left);repeat[0]={true,160}; }
            if (wparam==VK_RIGHT) { action(Action::Right);repeat[1]={true,160}; }
            if (wparam==VK_DOWN) { action(Action::Down);repeat[2]={true,35}; }
            if (wparam==VK_UP || wparam=='X') action(Action::Rotate);
            if (wparam=='Z') action(Action::Counter);
            if (wparam=='C' || wparam==VK_SHIFT) action(Action::Hold);
            if (wparam==VK_SPACE) action(Action::Drop);
        }
        InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_DESTROY: saveBest();KillTimer(window,1);PostQuitMessage(0);return 0;
    default: return DefWindowProcW(window,message,wparam,lparam);
    }
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    SetProcessDPIAware();loadBest();
    WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=instance;
    wc.lpszClassName=L"AfterHoursTetris";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return 1;
    RECT desktop{};SystemParametersInfoW(SPI_GETWORKAREA,0,&desktop,0);
    const double scale=std::min(1.0,(desktop.bottom-desktop.top-90)/double(CanvasHeight));
    RECT bounds{0,0,static_cast<LONG>(CanvasWidth*scale),static_cast<LONG>(CanvasHeight*scale)};
    AdjustWindowRect(&bounds,WS_OVERLAPPEDWINDOW,FALSE);
    HWND window=CreateWindowExW(0,wc.lpszClassName,L"Tetris - After Hours Arcade | C++",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,nullptr,nullptr,instance,nullptr);
    if (!window) return 1;
    ShowWindow(window,show);UpdateWindow(window);
    MSG message{};int result;
    while ((result=static_cast<int>(GetMessageW(&message,nullptr,0,0)))>0) { TranslateMessage(&message);DispatchMessageW(&message); }
    return result<0?1:static_cast<int>(message.wParam);
}
