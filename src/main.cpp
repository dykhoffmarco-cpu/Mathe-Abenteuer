#include <SDL.h>
#include <emscripten.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>

enum Screen { MENU, SETTINGS, GAME, RESULT, LEADERBOARD, EXIT_SCREEN };
enum Mode { PLUS_MODE, MINUS_MODE, ENDLESS_MODE, ADVENTURE_MODE };
static SDL_Window* window=nullptr;
static SDL_Renderer* renderer=nullptr;
static Screen screen=MENU;
static Mode mode=PLUS_MODE;
static int numberLimit=10, questionCount=10, questionIndex=0, correctCount=0, wrongCount=0;
static int a=1,b=1,solution=2;
static int bestPlus=0,bestMinus=0,bestEndless=0,bestAdventure=0;
static int adventureLevel=1, adventureStars=0, timeLeft=60;
static int adventureCorrect=0;
static bool isBossLevel=false, levelWon=false, soundOn=true, inputFocused=false, currentAddition=true;
static bool feedbackCorrect=false, hasPreviousQuestion=false;
static Uint32 timerStarted=0;
static std::string playerName="Spieler", answerInput, feedback;
static int lastQuestionA=-1,lastQuestionB=-1;
static const char* keypadLabels[12]={"1","2","3","4","5","6","7","8","9","LOESCH","0","PRUEFEN"};

struct Color { Uint8 r,g,b,a; };
static const Color BG{245,247,252,255}, NAVY{34,45,74,255}, BLUE{75,105,220,255};
static const Color PURPLE{132,91,210,255}, GREEN{43,166,112,255}, RED{214,75,82,255};
static const Color WHITE{255,255,255,255}, MUTED{115,126,148,255}, PALE{229,234,245,255};
static const Color YELLOW{255,196,77,255};

static void setColor(Color c) { SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a); }
static void fillRect(int x,int y,int w,int h,Color c) {
    setColor(c); SDL_Rect r{x,y,w,h}; SDL_RenderFillRect(renderer,&r);
}
static void outlineRect(int x,int y,int w,int h,Color c) {
    setColor(c); SDL_Rect r{x,y,w,h}; SDL_RenderDrawRect(renderer,&r);
}
static void line(int x1,int y1,int x2,int y2,Color c) {
    setColor(c); SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
}

// Kleine eingebaute 5x7-Schrift; dadurch werden keine zusätzlichen Font-Dateien benoetigt.
static const char* glyph(char c) {
    switch(c) {
    case 'A': return "01110""10001""10001""11111""10001""10001""10001";
    case 'B': return "11110""10001""10001""11110""10001""10001""11110";
    case 'C': return "01111""10000""10000""10000""10000""10000""01111";
    case 'D': return "11110""10001""10001""10001""10001""10001""11110";
    case 'E': return "11111""10000""10000""11110""10000""10000""11111";
    case 'F': return "11111""10000""10000""11110""10000""10000""10000";
    case 'G': return "01111""10000""10000""10111""10001""10001""01111";
    case 'H': return "10001""10001""10001""11111""10001""10001""10001";
    case 'I': return "11111""00100""00100""00100""00100""00100""11111";
    case 'J': return "00111""00010""00010""00010""10010""10010""01100";
    case 'K': return "10001""10010""10100""11000""10100""10010""10001";
    case 'L': return "10000""10000""10000""10000""10000""10000""11111";
    case 'M': return "10001""11011""10101""10101""10001""10001""10001";
    case 'N': return "10001""11001""10101""10011""10001""10001""10001";
    case 'O': return "01110""10001""10001""10001""10001""10001""01110";
    case 'P': return "11110""10001""10001""11110""10000""10000""10000";
    case 'Q': return "01110""10001""10001""10001""10101""10010""01101";
    case 'R': return "11110""10001""10001""11110""10100""10010""10001";
    case 'S': return "01111""10000""10000""01110""00001""00001""11110";
    case 'T': return "11111""00100""00100""00100""00100""00100""00100";
    case 'U': return "10001""10001""10001""10001""10001""10001""01110";
    case 'V': return "10001""10001""10001""10001""10001""01010""00100";
    case 'W': return "10001""10001""10001""10101""10101""10101""01010";
    case 'X': return "10001""10001""01010""00100""01010""10001""10001";
    case 'Y': return "10001""10001""01010""00100""00100""00100""00100";
    case 'Z': return "11111""00001""00010""00100""01000""10000""11111";
    case '0': return "01110""10001""10011""10101""11001""10001""01110";
    case '1': return "00100""01100""00100""00100""00100""00100""01110";
    case '2': return "01110""10001""00001""00010""00100""01000""11111";
    case '3': return "11110""00001""00001""01110""00001""00001""11110";
    case '4': return "00010""00110""01010""10010""11111""00010""00010";
    case '5': return "11111""10000""10000""11110""00001""00001""11110";
    case '6': return "01110""10000""10000""11110""10001""10001""01110";
    case '7': return "11111""00001""00010""00100""01000""01000""01000";
    case '8': return "01110""10001""10001""01110""10001""10001""01110";
    case '9': return "01110""10001""10001""01111""00001""00001""01110";
    case '+': return "00000""00100""00100""11111""00100""00100""00000";
    case '-': return "00000""00000""00000""11111""00000""00000""00000";
    case '=': return "00000""11111""00000""11111""00000""00000""00000";
    case ':': return "00000""00100""00100""00000""00100""00100""00000";
    case '.': return "00000""00000""00000""00000""00000""00110""00110";
    case '!': return "00100""00100""00100""00100""00100""00000""00100";
    case '?': return "01110""10001""00001""00010""00100""00000""00100";
    case '/': return "00001""00010""00010""00100""01000""01000""10000";
    case '_': return "00000""00000""00000""00000""00000""00000""11111";
    case ' ': return "00000""00000""00000""00000""00000""00000""00000";
    default: return "00000""00000""00000""00000""00000""00000""00000";
    }
}
static std::string upper(std::string s) {
    for(char& c:s) if(c>='a'&&c<='z') c=char(c-'a'+'A');
    return s;
}
static int textWidth(const std::string& s,int scale) { return (int)s.size()*6*scale-scale; }
static void drawText(const std::string& raw,int x,int y,int scale,Color color,bool centered=false) {
    std::string s=upper(raw);
    if(centered) x-=textWidth(s,scale)/2;
    setColor(color);
    for(size_t i=0;i<s.size();++i) {
        const char* bits=glyph(s[i]);
        for(int row=0;row<7;++row) for(int col=0;col<5;++col)
            if(bits[row*5+col]=='1') {
                SDL_Rect r{x+(int)i*6*scale+col*scale,y+row*scale,scale,scale};
                SDL_RenderFillRect(renderer,&r);
            }
    }
}
static bool inside(int x,int y,int rx,int ry,int rw,int rh) {
    return x>=rx&&x<=rx+rw&&y>=ry&&y<=ry+rh;
}
static void button(int x,int y,int w,int h,const std::string& label,Color c,bool selected=false) {
    fillRect(x,y,w,h,selected?PURPLE:c);
    outlineRect(x,y,w,h,selected?PURPLE:PALE);
    drawText(label,x+w/2,y+h/2-7,2,WHITE,true);
}

static void loadData(){
 char savedName[64]={0};
 EM_ASM({var n=localStorage.getItem('ma_player_name');if(n)stringToUTF8(n,$0,$1);},savedName,(int)sizeof(savedName));
 if(savedName[0])playerName=savedName;
 bestPlus=EM_ASM_INT({return +(localStorage.getItem('ma_best_plus')||0)});
 bestMinus=EM_ASM_INT({return +(localStorage.getItem('ma_best_minus')||0)});
 bestEndless=EM_ASM_INT({return +(localStorage.getItem('ma_best_endless')||0)});
 bestAdventure=EM_ASM_INT({return +(localStorage.getItem('ma_best_adventure')||0)});
 adventureLevel=EM_ASM_INT({return Math.max(1,+(localStorage.getItem('ma_level')||1))});
 adventureStars=EM_ASM_INT({return +(localStorage.getItem('ma_stars')||0)});
}
static void saveData(){
 EM_ASM({
  localStorage.setItem('ma_best_plus',String($0)); localStorage.setItem('ma_best_minus',String($1));
  localStorage.setItem('ma_best_endless',String($2)); localStorage.setItem('ma_best_adventure',String($3));
  localStorage.setItem('ma_level',String($4)); localStorage.setItem('ma_stars',String($5));
  localStorage.setItem('ma_player_name',UTF8ToString($6));
 },bestPlus,bestMinus,bestEndless,bestAdventure,adventureLevel,adventureStars,playerName.c_str());
}

static void playTone(bool good) {
    if (!soundOn) return;

    EM_ASM({
        try {
            var C = window.AudioContext || window.webkitAudioContext;
            if (!C) return;

            var c = window.__maAudio;
            if (!c) {
                c = new C();
                window.__maAudio = c;
            }

            if (c.state === 'suspended') c.resume();

            var o = c.createOscillator();
            var g = c.createGain();

            o.connect(g);
            g.connect(c.destination);

            o.frequency.value = $0 ? 660 : 220;
            g.gain.setValueAtTime(0.07, c.currentTime);
            g.gain.exponentialRampToValueAtTime(
                0.001, c.currentTime + 0.12
            );

            o.start();
            o.stop(c.currentTime + 0.13);
        } catch (e) {}
    }, good ? 1 : 0);
}
static void focusInput(){inputFocused=true;SDL_StartTextInput();SDL_Rect r{245,355,310,58};SDL_SetTextInputRect(&r);}
static void blurInput(){inputFocused=false;SDL_StopTextInput();}
static void makeQuestion(){
 answerInput.clear();feedback.clear();feedbackCorrect=false;
 int limit=numberLimit;
 if(mode==ADVENTURE_MODE){limit=std::min(1000,10+(adventureLevel-1)*10);if(isBossLevel)limit=std::min(1000,limit*2);}
 currentAddition=(mode==PLUS_MODE)||(mode==ENDLESS_MODE?(rand()%2==0):(mode==ADVENTURE_MODE&&(adventureLevel%2==1)));
 bool addition=currentAddition;
 do{
  if(addition){a=1+rand()%(std::max(2,limit-1));b=1+rand()%(std::max(1,limit-a));solution=a+b;}
  else{a=1+rand()%std::max(2,limit);b=1+rand()%a;solution=a-b;}
 }while(hasPreviousQuestion&&a==lastQuestionA&&b==lastQuestionB);
 lastQuestionA=a;lastQuestionB=b;hasPreviousQuestion=true;
}
static void startGame(){
 questionIndex=correctCount=wrongCount=0;hasPreviousQuestion=false;adventureCorrect=0;
 isBossLevel=(mode==ADVENTURE_MODE&&adventureLevel%5==0);
 if(mode==ADVENTURE_MODE){timeLeft=60;timerStarted=SDL_GetTicks();}
 screen=GAME;makeQuestion();focusInput();
}
static void finishGame(bool won=false){levelWon=won;blurInput();screen=RESULT;
 if(mode==PLUS_MODE&&correctCount>bestPlus)bestPlus=correctCount;
 if(mode==MINUS_MODE&&correctCount>bestMinus)bestMinus=correctCount;
 if(mode==ENDLESS_MODE&&correctCount>bestEndless)bestEndless=correctCount;
 if(mode==ADVENTURE_MODE&&correctCount>bestAdventure)bestAdventure=correctCount;
 saveData();
}
static void checkAnswer(){
 if(!feedback.empty()||answerInput.empty())return;
 int entered=0;try{entered=std::stoi(answerInput);}catch(...){return;}
 feedbackCorrect=(entered==solution);
 if(feedbackCorrect){++correctCount;++adventureCorrect;feedback="RICHTIG! SUPER!";playTone(true);}
 else{++wrongCount;feedback="RICHTIG IST "+std::to_string(solution);playTone(false);}
}
static void nextQuestion(){
 if(feedback.empty())return;
 ++questionIndex;
 if(mode==ADVENTURE_MODE){
  int needed=isBossLevel?5:10;
  if(questionIndex>=needed){
   adventureStars+=isBossLevel?5:2;++adventureLevel;finishGame(true);return;
  }
 }else if(mode!=ENDLESS_MODE&&questionIndex>=questionCount){finishGame(false);return;}
 makeQuestion();focusInput();
}
static void drawBackground(){fillRect(0,0,800,760,BG);fillRect(0,0,800,112,NAVY);}
static void drawMenu(){
 drawBackground();drawText("MATHE ABENTEUER",400,22,4,WHITE,true);drawText("DEIN RECHEN ABENTEUER BEGINNT",400,72,1,YELLOW,true);
 drawText("NAME:",95,132,2,NAVY);fillRect(190,120,420,42,WHITE);outlineRect(190,120,420,42,BLUE);
 drawText(playerName+(inputFocused?"_":""),205,133,2,BLUE);
 button(90,190,285,76,"PLUS",BLUE);button(425,190,285,76,"MINUS",GREEN);
 button(90,290,285,76,"ENDLOS",PURPLE);button(425,290,285,76,"ABENTEUER",YELLOW);
 button(90,400,620,66,"RANGLISTE",NAVY);button(90,490,620,62,"BEENDEN",RED);
 drawText("LEVEL "+std::to_string(adventureLevel)+"   STERNE "+std::to_string(adventureStars),400,590,2,PURPLE,true);
 drawText(std::string("SOUND: ")+(soundOn?"AN":"AUS")+"  -  TIPPE ZUM AENDERN",400,650,1,MUTED,true);
}
static void drawSettings(){
 drawBackground();drawText(mode==PLUS_MODE?"PLUS MODUS":mode==MINUS_MODE?"MINUS MODUS":"EINSTELLUNGEN",400,32,3,WHITE,true);
 drawText("ZAHLENRAUM",400,155,2,NAVY,true);
 button(90,195,180,58,"BIS 10",BLUE,numberLimit==10);button(310,195,180,58,"BIS 100",BLUE,numberLimit==100);button(530,195,180,58,"BIS 1000",BLUE,numberLimit==1000);
 if(mode!=ENDLESS_MODE){drawText("ANZAHL AUFGABEN",400,325,2,NAVY,true);button(90,365,130,56,"10",PURPLE,questionCount==10);button(235,365,130,56,"20",PURPLE,questionCount==20);button(380,365,130,56,"50",PURPLE,questionCount==50);button(525,365,130,56,"100",PURPLE,questionCount==100);}
 else drawText("UNBEGRENZT VIELE AUFGABEN",400,365,2,PURPLE,true);
 button(150,535,210,62,"ZURUECK",MUTED);button(440,535,210,62,"START",GREEN);
}
static void drawKey(int x,int y,int w,int h,const std::string& s){button(x,y,w,h,s,BLUE);}
static void drawGame(){
 drawBackground();
 std::string title=mode==PLUS_MODE?"PLUS":mode==MINUS_MODE?"MINUS":mode==ENDLESS_MODE?"ENDLOS":"ABENTEUER";
 drawText(title,400,20,3,WHITE,true);
 if(mode==ADVENTURE_MODE){
  drawText("LEVEL "+std::to_string(adventureLevel)+(isBossLevel?"  BOSS LEVEL":""),400,75,2,YELLOW,true);
  timeLeft=std::max(0,60-(int)((SDL_GetTicks()-timerStarted)/1000));
  drawText("ZEIT "+std::to_string(timeLeft)+" SEK",400,105,2,timeLeft<=10?RED:WHITE,true);
 }else drawText(mode==ENDLESS_MODE?"AUFGABE "+std::to_string(questionIndex+1):"AUFGABE "+std::to_string(questionIndex+1)+" VON "+std::to_string(questionCount),400,82,2,NAVY,true);
 fillRect(90,145,620,10,PALE);int total=mode==ADVENTURE_MODE?(isBossLevel?5:10):(mode==ENDLESS_MODE?10:questionCount);
 int progress=(questionIndex%std::max(1,total))*620/std::max(1,total);fillRect(90,145,progress,10,YELLOW);
 fillRect(105,185,590,125,WHITE);outlineRect(105,185,590,125,PALE);
 bool plus=currentAddition;
 drawText(std::to_string(a)+(plus?" + ":" - ")+std::to_string(b)+" = ?",400,220,5,NAVY,true);
 fillRect(225,330,350,62,WHITE);outlineRect(225,330,350,62,inputFocused?PURPLE:BLUE);
 bool blink=((SDL_GetTicks()/450)%2)==0;
 drawText(answerInput+(inputFocused&&blink?"_":""),400,348,3,BLUE,true);
 if(feedback.empty())drawText("ANTWORT EINTIPPEN ODER ZAHLENFELD NUTZEN",400,405,1,MUTED,true);
 else drawText(feedback,400,405,2,feedbackCorrect?GREEN:RED,true);
 drawText("RICHTIG "+std::to_string(correctCount)+"   FEHLER "+std::to_string(wrongCount),400,445,2,NAVY,true);
 // Grosses Touch-Zahlenfeld: funktioniert auch ohne eingeblendete Handy-Tastatur.
 const char* keys[12]={"1","2","3","4","5","6","7","8","9","LOESCH","0","PRUEFEN"};
 for(int i=0;i<12;i++){int col=i%3,row=i/3;int x=190+col*145,y=480+row*58;Color c=(i==11)?GREEN:(i==9?RED:BLUE);button(x,y,125,48,keys[i],c);}
 if(!feedback.empty())button(300,715,200,38,"WEITER",GREEN);
}
static void drawResult(){
 drawBackground();drawText(mode==ADVENTURE_MODE?(levelWon?"LEVEL GESCHAFFT!":"ZEIT ABGELAUFEN"):("RUNDE GESCHAFFT!"),400,35,3,WHITE,true);
 drawText(playerName,400,115,2,YELLOW,true);drawText("RICHTIG "+std::to_string(correctCount),400,195,3,GREEN,true);drawText("FEHLER "+std::to_string(wrongCount),400,250,3,RED,true);
 int n=correctCount+wrongCount;drawText("TREFFERQUOTE "+std::to_string(n?correctCount*100/n:0)+"%",400,325,2,NAVY,true);
 if(mode==ADVENTURE_MODE){drawText("LEVEL "+std::to_string(adventureLevel)+"   STERNE "+std::to_string(adventureStars),400,395,2,PURPLE,true);button(180,530,200,60,"WEITER",GREEN);button(420,530,200,60,"MENUE",BLUE);}
 else button(250,550,300,60,"HAUPTMENUE",GREEN);
}
static void drawLeaderboard(){
 drawBackground();drawText("DEINE RANGLISTE",400,38,3,WHITE,true);drawText("SPIELER: "+playerName,400,100,2,MUTED,true);
 drawText("PLUS: "+std::to_string(bestPlus),400,180,2,BLUE,true);drawText("MINUS: "+std::to_string(bestMinus),400,240,2,GREEN,true);
 drawText("ENDLOS: "+std::to_string(bestEndless),400,300,2,PURPLE,true);drawText("ABENTEUER: "+std::to_string(bestAdventure),400,360,2,YELLOW,true);
 drawText("LEVEL "+std::to_string(adventureLevel)+"   STERNE "+std::to_string(adventureStars),400,430,2,NAVY,true);button(250,550,300,60,"ZURUECK",BLUE);
}
static void render(){setColor(BG);SDL_RenderClear(renderer);if(screen==MENU)drawMenu();else if(screen==SETTINGS)drawSettings();else if(screen==GAME)drawGame();else if(screen==RESULT)drawResult();else if(screen==LEADERBOARD)drawLeaderboard();else{drawBackground();drawText("BIS ZUM NAECHSTEN MAL!",400,300,3,NAVY,true);}SDL_RenderPresent(renderer);}
static void handleClick(int x,int y){
 if(screen==MENU){
  if(inside(x,y,90,120,620,45)){focusInput();return;}
  if(inside(x,y,90,190,285,76)){mode=PLUS_MODE;screen=SETTINGS;blurInput();}
  else if(inside(x,y,425,190,285,76)){mode=MINUS_MODE;screen=SETTINGS;blurInput();}
  else if(inside(x,y,90,290,285,76)){mode=ENDLESS_MODE;screen=SETTINGS;blurInput();}
  else if(inside(x,y,425,290,285,76)){mode=ADVENTURE_MODE;blurInput();startGame();}
  else if(inside(x,y,90,400,620,66)){screen=LEADERBOARD;blurInput();}
  else if(inside(x,y,90,490,620,62)){screen=EXIT_SCREEN;blurInput();}
  else if(inside(x,y,280,635,240,40))soundOn=!soundOn;
 }else if(screen==SETTINGS){
  if(inside(x,y,90,195,180,58))numberLimit=10;else if(inside(x,y,310,195,180,58))numberLimit=100;else if(inside(x,y,530,195,180,58))numberLimit=1000;
  else if(mode!=ENDLESS_MODE&&inside(x,y,90,365,130,56))questionCount=10;else if(mode!=ENDLESS_MODE&&inside(x,y,235,365,130,56))questionCount=20;else if(mode!=ENDLESS_MODE&&inside(x,y,380,365,130,56))questionCount=50;else if(mode!=ENDLESS_MODE&&inside(x,y,525,365,130,56))questionCount=100;
  else if(inside(x,y,150,535,210,62))screen=MENU;else if(inside(x,y,440,535,210,62))startGame();
 }else if(screen==GAME){
  if(!feedback.empty()){if(inside(x,y,300,715,200,38))nextQuestion();return;}
  if(inside(x,y,225,330,350,62)){focusInput();return;}
  for(int i=0;i<12;i++){int col=i%3,row=i/3,rx=190+col*145,ry=480+row*58;if(inside(x,y,rx,ry,125,48)){
    if(i==11)checkAnswer();else if(i==9){if(!answerInput.empty())answerInput.pop_back();focusInput();}else{answerInput+=keypadLabels[i];focusInput();}return;
   }}
 }else if(screen==RESULT){
  if(mode==ADVENTURE_MODE){if(inside(x,y,180,530,200,60)&&levelWon){startGame();}else if(inside(x,y,420,530,200,60))screen=MENU;}
  else if(inside(x,y,250,550,300,60))screen=MENU;
 }else if(screen==LEADERBOARD){if(inside(x,y,250,550,300,60))screen=MENU;}
 else if(screen==EXIT_SCREEN){screen=MENU;}
}
static void mainLoop(){
 SDL_Event e;while(SDL_PollEvent(&e)){
  if(e.type==SDL_QUIT){screen=EXIT_SCREEN;blurInput();}
  if(e.type==SDL_MOUSEBUTTONDOWN)handleClick(e.button.x,e.button.y);
  if(e.type==SDL_TEXTINPUT){if(screen==MENU&&inputFocused){if(playerName=="Spieler")playerName.clear();if(playerName.size()<14)playerName+=e.text.text;}
   else if(screen==GAME&&feedback.empty()&&inputFocused){for(char c:std::string(e.text.text))if(c>='0'&&c<='9'&&answerInput.size()<5)answerInput+=c;}}
  if(e.type==SDL_KEYDOWN){if(e.key.keysym.sym==SDLK_BACKSPACE){if(screen==MENU&&inputFocused&&!playerName.empty())playerName.pop_back();if(screen==GAME&&feedback.empty()&&!answerInput.empty())answerInput.pop_back();}
   if(e.key.keysym.sym==SDLK_RETURN){if(screen==GAME){if(feedback.empty())checkAnswer();else nextQuestion();}else if(screen==MENU&&inputFocused)blurInput();}
   if(e.key.keysym.sym==SDLK_ESCAPE){blurInput();if(screen==GAME||screen==SETTINGS||screen==LEADERBOARD)screen=MENU;}}
 }
 if(screen==GAME&&mode==ADVENTURE_MODE){timeLeft=std::max(0,60-(int)((SDL_GetTicks()-timerStarted)/1000));if(timeLeft<=0)finishGame(false);}
 render();
}
int main(){
 srand((unsigned)time(nullptr));loadData();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)!=0)return 1;
 window=SDL_CreateWindow("Mathe-Abenteuer 3.0",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,800,760,SDL_WINDOW_SHOWN);
 if(!window)return 1;
 renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!renderer)renderer=SDL_CreateRenderer(window,-1,0);if(!renderer)return 1;
 SDL_RenderSetLogicalSize(renderer,800,760);
 EM_ASM({
  var vp=document.querySelector('meta[name="viewport"]');
  if(!vp){vp=document.createElement('meta');vp.name='viewport';document.head.appendChild(vp);}
  vp.content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover';
  var c=document.querySelector('canvas');if(c){c.setAttribute('tabindex','0');c.style.touchAction='manipulation';c.style.width='100%';c.style.height='auto';}
 });
 SDL_StartTextInput();SDL_StopTextInput();
 emscripten_set_main_loop(mainLoop,0,1);return 0;
}
