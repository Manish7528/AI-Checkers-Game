#include <SFML/Graphics.hpp>
#include <vector>
#include <iostream>
#include <algorithm>
#include <thread>
#include <cmath>
#include <unordered_map>
#include <string>
#include <optional>

using namespace sf;
using namespace std;
using namespace std::this_thread;

// ─── CONSTANTS & PALETTE ───
const int EMPTY=0, PLAYER=1, AI=2;
const int N=8, CELL=80;
const float RADIUS = 32.f;
const float WIN_W = N * CELL + 260.f; // Extra panel width
const float WIN_H = N * CELL + 100.f; // Extra height for footer/info

const Color C_DARK   {45,  28,  20 };
const Color C_LIGHT  {235, 210, 178};
const Color C_BG     {22,  14,  10 };
const Color C_PANEL  {35,  22,  15 };
const Color C_GOLD   {212, 175,  55 };
const Color C_BORDER {100,  70,  40 };
const Color C_RED1   {190,  40,  30 };
const Color C_RED2   {240,  80,  60 };
const Color C_BLU1   {30,   80, 170 };
const Color C_BLU2   {70,  140, 230 };

// Power-up Offsets
const int ARCHER = 10, BOMBER = 20, WIZARD = 30;
const int KING = 100; // King Offset

// ─── GLOBALS for SCORE & TIMER ───
int pScore = 0, aiScore = 0;
float gameTimer = 300.0f; 
bool timerActive = false;

// ─── GLOBALS ───
vector<vector<int>> board(N, vector<int>(N,0));
int gameMode=0; // 1 PvAI, 2 PvP
int menuState=0; // 0: Mode, 1: Difficulty, 2: Timer Select, 3: Game
bool playerTurn=true;
int gameResult=0;

vector<vector<vector<int>>> history;
int historyIndex=0;

bool isAnimating=false, isAIMove=false, isCaptureMove=false;
Vector2f animStart, animEnd, animCurrent;
int animPiece;
float animProgress=0.0f;

struct Move{
    int x1,y1,x2,y2;
    vector<pair<int,int>> captures;
    bool isTeleport = false;
    bool isShot = false;
};

int selectedX=-1, selectedY=-1;
vector<Move> currentMoves, allMoves;
int difficulty=4;

unordered_map<string,int> TT;

// ─── HASH & UTILS ───
string boardHash(){
    string s="";
    for(auto &r:board)
        for(int x:r) s+=char('0'+x);
    return s;
}

Vector2f tileCenter(int row, int col) {
    return { col * (float)CELL + CELL / 2.f, row * (float)CELL + CELL / 2.f };
}

// ─── UI HELPER (SFML 3.0 FIXED) ───
void drawMenuButton(RenderWindow& w, Font& f, Vector2f pos, string txt, Color base, bool hovered) {
    RectangleShape btn({320.f, 60.f});
    btn.setOrigin({160.f, 30.f});
    btn.setPosition(pos);
    btn.setFillColor(hovered ? Color(base.r + 30, base.g + 30, base.b + 30) : base);
    btn.setOutlineThickness(hovered ? 4.f : 2.f);
    btn.setOutlineColor(C_GOLD);
    w.draw(btn);

    Text t(f, txt, 22);
    FloatRect bounds = t.getLocalBounds();
    t.setOrigin({bounds.size.x/2.f, bounds.size.y/2.f + 5.f});
    t.setPosition(pos);
    t.setFillColor(Color::White);
    w.draw(t);
}

// ─── PIECE RENDERING ───
void drawPiece(RenderWindow& w, Vector2f pos, int val, bool selected, float pulse) {
    int owner = (val % 10 == PLAYER) ? PLAYER : AI;
    bool isKing = (val >= KING);
    // Remove King offset to find power-up type
    int cleanVal = val % KING;
    int type = (cleanVal >= 30) ? 3 : (cleanVal >= 20) ? 2 : (cleanVal >= 10) ? 1 : 0;
    
    Color base = (owner == PLAYER) ? C_RED1 : C_BLU1;
    Color hi   = (owner == PLAYER) ? C_RED2 : C_BLU2;

    // Shadow
    CircleShape shadow(RADIUS + 3);
    shadow.setFillColor({0, 0, 0, 80});
    shadow.setOrigin({RADIUS + 3, RADIUS + 3});
    shadow.setPosition(pos + Vector2f(3, 4));
    w.draw(shadow);

    if (selected) {
        CircleShape glow(RADIUS + 8 + pulse);
        glow.setFillColor({255, 220, 50, 60});
        glow.setOrigin({RADIUS + 8 + pulse, RADIUS + 8 + pulse});
        glow.setPosition(pos);
        w.draw(glow);
    }

    CircleShape outer(RADIUS);
    outer.setFillColor(base);
    outer.setOutlineColor(isKing ? C_GOLD : Color(255, 255, 255, 40));
    outer.setOutlineThickness(isKing ? 4.f : 2.f);
    outer.setOrigin({RADIUS, RADIUS});
    outer.setPosition(pos);
    w.draw(outer);

    Color coreColor = hi;
    if (type == 1) coreColor = Color::Magenta;      // Archer
    if (type == 2) coreColor = Color(255, 140, 0); // Bomber
    if (type == 3) coreColor = Color::Cyan;        // Wizard

    CircleShape inner(RADIUS * 0.65f);
    inner.setFillColor(coreColor);
    inner.setOrigin({RADIUS * 0.65f, RADIUS * 0.65f});
    inner.setPosition(pos + Vector2f(-RADIUS * 0.18f, -RADIUS * 0.18f));
    w.draw(inner);

    if (isKing) {
        // Simple Crown indicator
        CircleShape crown(RADIUS * 0.3f, 3);
        crown.setFillColor(C_GOLD);
        crown.setOrigin({RADIUS * 0.3f, RADIUS * 0.3f});
        crown.setPosition(pos);
        w.draw(crown);
    }

    CircleShape spec(RADIUS * 0.2f);
    spec.setFillColor({255, 255, 255, 120});
    spec.setOrigin({RADIUS * 0.2f, RADIUS * 0.2f});
    spec.setPosition(pos + Vector2f(-RADIUS * 0.32f, -RADIUS * 0.32f));
    w.draw(spec);
}

// ─── INIT ───
void init(){
    playerTurn=true;
    gameResult=0;
    pScore = 0; aiScore = 0;
    timerActive = true;
    TT.clear();

    for(int i=0;i<N;i++)
        for(int j=0;j<N;j++)
            board[i][j]=0;

    for(int i=0;i<3;i++)
        for(int j=0;j<N;j++)
            if((i+j)%2) board[i][j]=AI;

    for(int i=5;i<8;i++)
        for(int j=0;j<N;j++)
            if((i+j)%2) board[i][j]=PLAYER;

    // Distribute Power-ups
    board[0][1] = AI + ARCHER; board[0][7] = AI + WIZARD; board[2][1] = AI + BOMBER;
    board[7][0] = PLAYER + ARCHER; board[7][6] = PLAYER + WIZARD; board[5][6] = PLAYER + BOMBER;

    history.clear();
    history.push_back(board);
    historyIndex=0;
}

// ─── MOVES + POWERUP + KING LOGIC ───
vector<Move> getMoves(bool isAI){
    vector<Move> moves;
    int turn = isAI ? AI : PLAYER;

    for(int i=0;i<N;i++){
        for(int j=0;j<N;j++){
            int val = board[i][j];
            if(val == EMPTY || (val % 10 != turn)) continue;

            bool isKing = (val >= KING);
            int cleanVal = val % KING;
            int type = (cleanVal >= 30) ? 3 : (cleanVal >= 20) ? 2 : (cleanVal >= 10) ? 1 : 0;

            // POWERUP: Wizard Teleport
            if(type == 3) {
                for(int r=0; r<N; r++) for(int c=0; c<N; c++)
                    if((r+c)%2 != 0 && board[r][c] == EMPTY)
                        moves.push_back({i, j, r, c, {}, true, false});
            }

            // POWERUP: Archer Shot
            if(type == 1) {
                for(int dr : {-2, 2}) for(int dc : {-2, 2}) {
                    int tx = i + dr, ty = j + dc;
                    if(tx>=0 && tx<N && ty>=0 && ty<N && board[tx][ty] != EMPTY) {
                        if(board[tx][ty] % 10 != turn) moves.push_back({i, j, i, j, {{tx, ty}}, false, true});
                    }
                }
            }

            // Normal Movement / King Movement
            vector<int> xDirs;
            if (isKing) {
                xDirs = {1, -1};
            } else {
                xDirs = {isAI ? 1 : -1};
            }

            for(int dx : xDirs){
                for(int dy : {-1, 1}){
                    int nx=i+dx, ny=j+dy;

                    // Simple Slide
                    if(nx>=0 && ny>=0 && nx<N && ny<N && board[nx][ny]==EMPTY)
                        moves.push_back({i,j,nx,ny,{}});

                    // Jump
                    int cx=i+2*dx, cy=j+2*dy;
                    if(cx>=0 && cy>=0 && cx<N && cy<N && board[cx][cy]==EMPTY){
                        if(board[nx][ny]!=EMPTY && board[nx][ny]%10!=turn)
                            moves.push_back({i,j,cx,cy,{{nx,ny}}});
                    }
                }
            }
        }
    }

    bool cap=false;
    for(auto &m:moves) if(!m.captures.empty()) cap=true;

    if(cap){
        vector<Move> res;
        for(auto &m:moves)
            if(!m.captures.empty()) res.push_back(m);
        moves=res;
    }

    sort(moves.begin(), moves.end(), [](Move &a, Move &b){
        return a.captures.size() > b.captures.size();
    });

    return moves;
}

// ─── SCORING PROCESSOR ───
void processScoring(const Move& m, bool isAI) {
    if(m.captures.empty()) return;
    int points = 0;
    for(auto& c : m.captures) {
        int victim = board[c.first][c.second];
        points += (victim >= KING) ? 20 : 10;
    }
    if(m.captures.size() > 1) points += 50; // MULTI-CAPTURE BONUS
    if(isAI) aiScore += points; else pScore += points;
}

// ─── APPLY MOVE ───
void applyMove(Move m, bool ai=false, bool isSimulating=false){
    // Score before pieces are removed, only if not simulating in AI
    if(!isSimulating) processScoring(m, ai);

    int piece=board[m.x1][m.y1];
    isCaptureMove=!m.captures.empty();

    animStart=tileCenter(m.x1, m.y1);
    animEnd=tileCenter(m.x2, m.y2);
    animCurrent=animStart;
    animPiece=piece;
    animProgress=0;
    isAnimating= !m.isShot && !m.isTeleport && !isSimulating;
    isAIMove=ai;

    if(!m.isShot) {
        board[m.x1][m.y1]=EMPTY;
        
        // KING PROMOTION
        if (!ai && m.x2 == 0) piece |= KING;
        if (ai && m.x2 == N-1) piece |= KING;
        
        board[m.x2][m.y2]=piece;
    }

    for(auto c:m.captures) {
        int victim = board[c.first][c.second];
        board[c.first][c.second]=EMPTY;
        // Bomber Logic (Check clean value)
        int cleanVictim = victim % KING;
        if(cleanVictim >= 20 && cleanVictim < 30 && !m.isShot) board[m.x2][m.y2] = EMPTY; 
    }

    // Original Multi-Jump Logic
    if(!m.captures.empty() && !m.isShot && !m.isTeleport){
        int x=m.x2, y=m.y2;
        auto nextMoves=getMoves(ai);
        for(auto &nm:nextMoves){
            if(nm.x1==x && nm.y1==y && !nm.captures.empty()){
                applyMove(nm, ai, isSimulating);
                break;
            }
        }
    }
}

// ─── EVAL + MINIMAX ───
int eval(){
    int s=0;
    for(auto &r:board)
        for(int x:r){
            if(x==0) continue;
            int owner = (x % 10 == PLAYER) ? PLAYER : AI;
            int cleanVal = x % KING;
            int val = (cleanVal >= 10) ? 3 : 1;
            if (x >= KING) val += 5; // King value

            if(owner==AI) s += val;
            if(owner==PLAYER) s -= val;
        }
    return s;
}

int minimax(int depth,int alpha,int beta,bool maximizing){
    string key=boardHash()+to_string(depth)+(maximizing?'M':'m');
    if(TT.count(key)) return TT[key];

    if(depth==0) return eval();

    auto moves=getMoves(maximizing);
    if(moves.empty()) return eval();

    int best;

    if(maximizing){
        best=-10000;
        for(auto &m:moves){
            auto temp=board;
            applyMove(m, true, true); // Simulate
            int val=minimax(depth-1,alpha,beta,false);
            board=temp;
            best=max(best,val);
            alpha=max(alpha,val);
            if(beta<=alpha) break;
        }
    }else{
        best=10000;
        for(auto &m:moves){
            auto temp=board;
            applyMove(m, false, true); // Simulate
            int val=minimax(depth-1,alpha,beta,true);
            board=temp;
            best=min(best,val);
            beta=min(beta,val);
            if(beta<=alpha) break;
        }
    }

    return TT[key]=best;
}

void aiMove(){
    auto moves=getMoves(true);
    if(moves.empty()) return;
    int best=-10000; Move bestM = moves[0];

    for(auto m:moves){
        auto temp=board;
        applyMove(m, true, true); // Simulate
        int val=minimax(difficulty,-10000,10000,false);
        board=temp;

        if(val>best){ best=val; bestM=m; }
    }

    sleep_for(milliseconds(300));
    applyMove(bestM, true, false); // Real move
}

void checkWin(){
    int p=0,a=0;
    for(auto &r:board)
        for(int x:r){
            if(x%10==PLAYER) p++;
            if(x%10==AI) a++;
        }

    // WIN BY PIECES OR WIN BY TIMER SCORE
    if(p==0 || (timerActive && gameTimer <= 0 && aiScore > pScore)) gameResult=2;
    if(a==0 || (timerActive && gameTimer <= 0 && pScore > aiScore)) gameResult=1;
}

// ─── MAIN LOOP ───
int main(){
    RenderWindow win(VideoMode({(unsigned)WIN_W, (unsigned)WIN_H}),"FINAL CHECKERS PRO");
    win.setFramerateLimit(60);

    Font font;
    bool hasFont = false;
    for(auto& path : {"arial.ttf", "Roboto-Regular.ttf", "C:/Windows/Fonts/arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"}) {
        if(font.openFromFile(path)) { hasFont = true; break; }
    }

    init();
    Clock sfClock;

    while(win.isOpen()){
        float dt = sfClock.restart().asSeconds();
        float pulse = std::sin(sfClock.getElapsedTime().asSeconds() * 4.f) * 3.f;
        Vector2f mousePos = (Vector2f)Mouse::getPosition(win);

        // TIMER COUNTDOWN
        if(menuState == 3 && !gameResult && timerActive) {
            gameTimer -= dt;
            if(gameTimer <= 0) { gameTimer = 0; checkWin(); }
        }

        while(auto e=win.pollEvent()){
            if(e->is<Event::Closed>()) win.close();

            // MENU Logic
            if(menuState==0 && e->is<Event::MouseButtonPressed>()){
                if(mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160) {
                    if(mousePos.y > 220 && mousePos.y < 280) { gameMode=1; menuState=1; }
                    if(mousePos.y > 300 && mousePos.y < 360) { gameMode=2; menuState=2; }
                }
            }
            // DIFFICULTY Logic
            else if(menuState==1 && e->is<Event::MouseButtonPressed>()){
                if(mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160) {
                    if(mousePos.y > 220 && mousePos.y < 280) { difficulty=2; menuState=2; }
                    if(mousePos.y > 300 && mousePos.y < 360) { difficulty=5; menuState=2; }
                    if(mousePos.y > 380 && mousePos.y < 440) { difficulty=7; menuState=2; }
                }
            }
            // TIMER SELECT Logic
            else if(menuState==2 && e->is<Event::MouseButtonPressed>()){
                if(mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160) {
                    if(mousePos.y > 220 && mousePos.y < 280) { gameTimer = 180.f; menuState=3; init(); }
                    if(mousePos.y > 300 && mousePos.y < 360) { gameTimer = 300.f; menuState=3; init(); }
                    if(mousePos.y > 380 && mousePos.y < 440) { gameTimer = 600.f; menuState=3; init(); }
                }
            }
            // GAME INPUT Logic
            else if(menuState==3 && e->is<Event::MouseButtonPressed>()){
                auto m=e->getIf<Event::MouseButtonPressed>();
                float mx = m->position.x;
                float my = m->position.y;
                float px = N * CELL + 20.f;

                // FIXED RESET BUTTON HITBOX
                if(mx >= px + 8 && mx <= px + 228 && my >= (N * CELL - 40) && my <= (N * CELL + 5)) {
                    menuState = 0; 
                    continue; 
                }

                if(!isAnimating && !gameResult){
                    if(gameMode==1 && !playerTurn) continue;

                    int x=(int)(my-10)/CELL;
                    int y=(int)(mx-10)/CELL;

                    if(x >= 0 && x < N && y >= 0 && y < N) {
                        if(selectedX==-1){
                            auto moves=getMoves(!playerTurn);
                            currentMoves.clear();
                            allMoves=moves;
                            for(auto mv:moves)
                                if(mv.x1==x && mv.y1==y)
                                    currentMoves.push_back(mv);

                            if(!currentMoves.empty()){
                                selectedX=x; selectedY=y;
                            }
                        }else{
                            for(auto mv:currentMoves)
                                if(mv.x2==x && mv.y2==y){
                                    applyMove(mv, !playerTurn, false);
                                    playerTurn=!playerTurn;

                                    if(gameMode==1 && !playerTurn){
                                        aiMove();
                                        playerTurn=true;
                                    }
                                    checkWin();
                                    history.push_back(board);
                                    historyIndex++;
                                }
                            selectedX=-1;
                            currentMoves.clear();
                        }
                    }
                }
            }

            // UNDO Logic
            if(e->is<Event::KeyPressed>()){
                auto k=e->getIf<Event::KeyPressed>();
                if(k->code==Keyboard::Key::U && historyIndex>0){
                    historyIndex--;
                    board=history[historyIndex];
                }
            }
        }

        // Animation logic
        if(isAnimating){
            animProgress+=(isAIMove?0.04f:0.12f);
            if(animProgress>=1){animProgress=1;isAnimating=false;}
            float t=animProgress;
            t=t*t*(3-2*t);
            animCurrent=animStart+(animEnd-animStart)*t;
            if(isCaptureMove) animCurrent.y-=40*sin(t*3.14159);
        }

        win.clear(C_BG);

        if(menuState < 3 && hasFont){
            string mt = (menuState==0) ? "POWER-UP CHECKERS" : (menuState==1) ? "DIFFICULTY" : "SELECT TIMER";
            Text title(font, mt, 45);
            title.setFillColor(C_GOLD);
            title.setOutlineThickness(2);
            title.setOutlineColor(Color::Black);
            FloatRect tb = title.getLocalBounds();
            title.setOrigin({tb.size.x/2.f, tb.size.y/2.f});
            title.setPosition({WIN_W/2.f, 100.f + pulse});
            win.draw(title);

            if(menuState == 0) {
                drawMenuButton(win, font, {WIN_W/2.f, 250.f}, "Player vs AI", C_RED1, (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 220 && mousePos.y < 280));
                drawMenuButton(win, font, {WIN_W/2.f, 330.f}, "Player vs Player", C_BLU1, (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 300 && mousePos.y < 360));
            } else if(menuState == 1) {
                drawMenuButton(win, font, {WIN_W/2.f, 250.f}, "Easy Mode", Color(50, 150, 50), (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 220 && mousePos.y < 280));
                drawMenuButton(win, font, {WIN_W/2.f, 330.f}, "Medium Mode", Color(150, 150, 50), (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 300 && mousePos.y < 360));
                drawMenuButton(win, font, {WIN_W/2.f, 410.f}, "Hard Mode", C_RED1, (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 380 && mousePos.y < 440));
            } else {
                drawMenuButton(win, font, {WIN_W/2.f, 250.f}, "3 Minutes", Color(100, 100, 200), (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 220 && mousePos.y < 280));
                drawMenuButton(win, font, {WIN_W/2.f, 330.f}, "5 Minutes", Color(100, 100, 200), (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 300 && mousePos.y < 360));
                drawMenuButton(win, font, {WIN_W/2.f, 410.f}, "10 Minutes", Color(100, 100, 200), (mousePos.x > WIN_W/2.f - 160 && mousePos.x < WIN_W/2.f + 160 && mousePos.y > 380 && mousePos.y < 440));
            }

        } else {
            // Draw Board Frame
            RectangleShape frame({N*CELL + 20.f, N*CELL + 20.f}); frame.setPosition({0,0});
            frame.setFillColor({60, 38, 22}); frame.setOutlineColor(C_GOLD); frame.setOutlineThickness(3); win.draw(frame);

            for(int i=0;i<N;i++) for(int j=0;j<N;j++){
                RectangleShape cell({(float)CELL, (float)CELL});
                cell.setPosition({j * (float)CELL + 10.f, i * (float)CELL + 10.f});
                cell.setFillColor((i + j) % 2 == 0 ? C_LIGHT : C_DARK); win.draw(cell);

                // Highlight Moves
                for(auto mv:currentMoves) if(mv.x2==i && mv.y2==j) {
                    CircleShape d(10.f); d.setOrigin({10.f,10.f}); d.setPosition(tileCenter(i,j) + Vector2f(10.f,10.f));
                    d.setFillColor(mv.isTeleport ? Color::Cyan : Color::Green); win.draw(d);
                }

                if(board[i][j]){
                    if(isAnimating && i==(int)(animEnd.y/CELL) && j==(int)(animEnd.x/CELL)) continue;
                    drawPiece(win, tileCenter(i,j) + Vector2f(10.f,10.f), board[i][j], (i==selectedX && j==selectedY), pulse);
                }
            }

            if(isAnimating) drawPiece(win, animCurrent + Vector2f(10.f,10.f), animPiece, false, 0);

            // SIDE PANEL
            float px = N * CELL + 20.f;
            RectangleShape panel({240.f, (float)N*CELL + 20.f}); panel.setPosition({px - 10.f, 0}); panel.setFillColor(C_PANEL); win.draw(panel);
            
            if(hasFont) {
                // UI: SCORING & TIMER
                Text sc(font, "RED: " + to_string(pScore) + "  BLU: " + to_string(aiScore), 18);
                sc.setFillColor(C_GOLD); sc.setPosition({px + 10.f, 10.f}); win.draw(sc);
                
                int mins = (int)gameTimer / 60; int secs = (int)gameTimer % 60;
                string tStr = (secs < 10) ? "0" + to_string(secs) : to_string(secs);
                Text tm(font, "TIME: " + to_string(mins) + ":" + tStr, 18);
                tm.setFillColor(gameTimer < 30 ? Color::Red : Color::White);
                tm.setPosition({px + 10.f, 35.f}); win.draw(tm);

                Text h(font, "GAME RULES", 22); h.setFillColor(C_GOLD); h.setPosition({px + 10.f, 70.f}); win.draw(h);
                string r = "POWERS:\n- ARCHER (Purp)\n- BOMBER (Orng)\n- WIZARD (Cyan)\n\n+50 pts Multi-jump\nPress 'U' to UNDO";
                Text rt(font, r, 15); rt.setPosition({px + 10.f, 100.f}); win.draw(rt);
                
                if(gameResult) {
                    Text winT(font, gameResult==1?"RED WINS!":"BLUE WINS!", 28);
                    winT.setFillColor(C_GOLD); winT.setPosition({px+10.f, 380.f}); winT.setOutlineThickness(2); winT.setOutlineColor(Color::Black); win.draw(winT);
                }

                // Reset Button
                RectangleShape btn({220.f, 45.f}); btn.setPosition({px+8.f, (float)N*CELL - 40.f}); btn.setFillColor({70,45,20}); win.draw(btn);
                Text bt(font, "RESET GAME", 18); bt.setPosition({px+55.f, (float)N*CELL - 30.f}); win.draw(bt);
            }
        }
        win.display();
    }
    return 0;
}
