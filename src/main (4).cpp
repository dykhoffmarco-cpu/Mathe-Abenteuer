#include <SDL.h>
#include <emscripten.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>


#include <emscripten/html5.h>
#include <cmath>

enum Screen { DEVICE_PICK, MENU, SETTINGS, GAME, RESULT, ADVENTURE_MAP, LEADERBOARD };
enum Mode { PLUS_MODE, MINUS_MODE, ENDLESS_MODE, ADVENTURE_MODE };
enum DeviceLayout { AUTO_LAYOUT, MOBILE_LAYOUT, DESKTOP_LAYOUT };

static SDL_Window* window=nullptr;
static SDL_Renderer* renderer=nullptr;
static Screen screen=DEVICE_PICK;
static Mode mode=PLUS_MODE;
static DeviceLayout layout=AUTO_LAYOUT;
static int W=800,H=680;
static int numberLimit=10, questionCount=10, questionIndex=0, correctCount=0, wrongCount=0;
static int a=1,b=1,solution=2,bestPlus=0,bestMinus=0,bestEndless=0,bestAdventure=0;
static int level=1, stars=0, timeLeft=60;
static bool isBoss=false, soundOn=true, addition=true, feedbackCorrect=false;
static bool inputActive=false, previousQuestion=false;
static std::string answerInput, feedback, playerName="SPIELER";
static int oldA=-1,oldB=-1;
static Uint32 gameStart=0;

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

static Color SKY{222,239,255,255}, INK{37,54,83,255}, ORANGE{255,151,66,255}, MINT{91,196,157,255};
static void loadData(){
 bestPlus=EM_ASM_INT({return +(localStorage.getItem('ma_plus')||0)});
 bestMinus=EM_ASM_INT({return +(localStorage.getItem('ma_minus')||0)});
 bestEndless=EM_ASM_INT({return +(localStorage.getItem('ma_endless')||0)});
 bestAdventure=EM_ASM_INT({return +(localStorage.getItem('ma_adventure')||0)});
 level=EM_ASM_INT({return Math.max(1,+(localStorage.getItem('ma_level')||1))});
 stars=EM_ASM_INT({return +(localStorage.getItem('ma_stars')||0)});
}
static void saveData(){
 EM_ASM({localStorage.setItem('ma_plus',$0);localStorage.setItem('ma_minus',$1);localStorage.setItem('ma_endless',$2);localStorage.setItem('ma_adventure',$3);localStorage.setItem('ma_level',$4);localStorage.setItem('ma_stars',$5);},
 bestPlus,bestMinus,bestEndless,bestAdventure,level,stars);
}
static void setDevice(DeviceLayout d){
 layout=d;
 if(d==MOBILE_LAYOUT){W=390;H=780;}else{W=1000;H=700;}
 SDL_RenderSetLogicalSize(renderer,W,H);
 screen=MENU;
}
static void requestFullscreen(){
 EM_ASM({
  var c=document.querySelector('canvas');
  if(c && c.requestFullscreen) c.requestFullscreen().catch(function(){});
 });
}
static void playTone(bool good){
 if(!soundOn)return;
 EM_ASM({try{var C=window.AudioContext||window.webkitAudioContext;if(!C)return;var c=window.__maAudio;if(!c){c=new C();window.__maAudio=c;}if(c.state==='suspended')c.resume();var o=c.createOscillator();var g=c.createGain();o.connect(g);g.connect(c.destination);o.frequency.value=$0?660:220;g.gain.setValueAtTime(.06,c.currentTime);g.gain.exponentialRampToValueAtTime(.001,c.currentTime+.14);o.start();o.stop(c.currentTime+.15);}catch(e){}},good?1:0);
}
static void focusInput(){
 inputActive=true;SDL_StartTextInput();
 SDL_Rect r{W/2-100,H/2+40,200,55};SDL_SetTextInputRect(&r);
}
static void blurInput(){inputActive=false;SDL_StopTextInput();}
static void makeQuestion(){
 answerInput.clear();feedback.clear();feedbackCorrect=false;
 int limit=numberLimit;
 if(mode==ADVENTURE_MODE)limit=std::min(1000,10+(level-1)*10);
 addition=(mode==PLUS_MODE)||(mode==ENDLESS_MODE?(rand()%2==0):(mode==ADVENTURE_MODE&&(level%2==1)));
 do{
  if(addition){a=1+rand()%std::max(2,limit-1);b=1+rand()%std::max(1,limit-a);solution=a+b;}
  else{a=1+rand()%std::max(2,limit);b=1+rand()%a;solution=a-b;}
 }while(previousQuestion&&a==oldA&&b==oldB);
 oldA=a;oldB=b;previousQuestion=true;
}
static void beginGame(){
 questionIndex=correctCount=wrongCount=0;previousQuestion=false;
 isBoss=(mode==ADVENTURE_MODE&&level%5==0);
 gameStart=SDL_GetTicks();screen=GAME;makeQuestion();focusInput();
}
static void endGame(){
 blurInput();screen=RESULT;
 if(mode==PLUS_MODE)bestPlus=std::max(bestPlus,correctCount);
 if(mode==MINUS_MODE)bestMinus=std::max(bestMinus,correctCount);
 if(mode==ENDLESS_MODE)bestEndless=std::max(bestEndless,correctCount);
 if(mode==ADVENTURE_MODE)bestAdventure=std::max(bestAdventure,correctCount);
 saveData();
}
static void checkAnswer(){
 if(!feedback.empty()||answerInput.empty())return;
 int n=0;try{n=std::stoi(answerInput);}catch(...){return;}
 feedbackCorrect=n==solution;
 if(feedbackCorrect){++correctCount;playTone(true);feedback="RICHTIG!";}else{++wrongCount;playTone(false);feedback="LOESUNG: "+std::to_string(solution);}
}
static void nextQuestion(){
 if(feedback.empty())return;
 ++questionIndex;
 int maxQ=mode==ADVENTURE_MODE?(isBoss?5:10):questionCount;
 if(mode!=ENDLESS_MODE&&questionIndex>=maxQ){
  if(mode==ADVENTURE_MODE){level++;stars+=isBoss?5:2;saveData();}
  endGame();return;
 }
 makeQuestion();focusInput();
}
static void background(){
 fillRect(0,0,W,H,SKY);
 fillRect(0,H-90,W,90,MINT);
 // Soft decorative hills
 fillRect(0,H-125,W,35,Color{187,224,190,255});
}
static void centeredButton(int y,int h,const std::string& s,Color c,int xPad=28){
 button(xPad,y,W-2*xPad,h,s,c);
}
static void drawDevicePick(){
 background();drawText("MATHE ABENTEUER",W/2,80,4,INK,true);
 drawText("WIE MOECHTEST DU SPIELEN?",W/2,170,2,INK,true);
 centeredButton(245,100,"HANDY VERSION",PURPLE,35);
 centeredButton(370,100,"PC VERSION",BLUE,35);
 drawText("DU KANNST DIE AUSWAHL SPAETER AENDERN",W/2,H-150,1,INK,true);
}
static void drawMenu(){
 background();
 drawText("MATHE ABENTEUER",W/2,35,layout==MOBILE_LAYOUT?3:4,INK,true);
 drawText("DEIN RECHEN-ABENTEUER",W/2,82,1,INK,true);
 if(layout==MOBILE_LAYOUT){
  button(25,125,W-50,66,"PLUS",BLUE,mode==PLUS_MODE);
  button(25,205,W-50,66,"MINUS",GREEN,mode==MINUS_MODE);
  button(25,285,W-50,66,"ENDLOS",PURPLE,mode==ENDLESS_MODE);
  button(25,365,W-50,66,"ABENTEUER KARTE",ORANGE);
  button(25,445,W-50,66,"RANGLISTE",INK);
  button(25,525,W-50,66,"VOLLbild",BLUE);
  drawText("LEVEL "+std::to_string(level)+"  STERNE "+std::to_string(stars),W/2,635,2,INK,true);
 }else{
  button(70,150,410,100,"PLUS",BLUE,mode==PLUS_MODE);
  button(520,150,410,100,"MINUS",GREEN,mode==MINUS_MODE);
  button(70,280,410,100,"ENDLOS",PURPLE,mode==ENDLESS_MODE);
  button(520,280,410,100,"ABENTEUER KARTE",ORANGE);
  button(70,420,410,80,"RANGLISTE",INK);
  button(520,420,410,80,"VOLLbild",BLUE);
  drawText("LEVEL "+std::to_string(level)+"  STERNE "+std::to_string(stars),W/2,570,2,INK,true);
 }
 drawText("PLUS / MINUS AUSWAEHLEN UND LOSLEGEN",W/2,H-55,1,INK,true);
}
static void drawSettings(){
 background();drawText(mode==PLUS_MODE?"PLUS":"MINUS",W/2,45,3,INK,true);
 drawText("ZAHLENRAUM",W/2,135,2,INK,true);
 int bw=(W-80)/3;
 button(20,180,bw,65,"BIS 10",BLUE,numberLimit==10);
 button(30+bw,180,bw,65,"BIS 100",BLUE,numberLimit==100);
 button(40+2*bw,180,bw,65,"BIS 1000",BLUE,numberLimit==1000);
 drawText("AUFGABEN",W/2,315,2,INK,true);
 int qW=(W-60)/4;
 for(int i=0;i<4;i++){int q[]={10,20,50,100};button(12+i*(qW+8),360,qW,62,std::to_string(q[i]),PURPLE,questionCount==q[i]);}
 centeredButton(500,70,"ZURUECK",MUTED);
 centeredButton(590,70,"SPIELEN!",GREEN);
}
static void drawAdventureMap(){
 background();drawText("ABENTEUER-KARTE",W/2,35,3,INK,true);
 drawText("TIPPE AUF EIN LEVEL",W/2,78,1,INK,true);
 // winding path of level nodes, map is vertically scrollable in later update
 int nodeCount=std::min(12,level+3);
 for(int i=0;i<nodeCount;i++){
  int row=i/4,col=i%4;
  int x=(row%2==0?55+col*(W-110)/3:W-55-col*(W-110)/3);
  int y=150+row*135;
  if(i<nodeCount-1){
   int nx=(row%2==0?55+(col+1)*(W-110)/3:W-55-(col+1)*(W-110)/3);
   if(col<3)line(x,y+20,nx,y+20,ORANGE);
  }
  Color c=(i+1<level)?GREEN:(i+1==level?ORANGE:PALE);
  fillRect(x-25,y-25,50,50,c);outlineRect(x-25,y-25,50,50,WHITE);
  drawText(std::to_string(i+1),x,y-8,2,WHITE,true);
  if((i+1)%5==0)drawText("BOSS",x,y+38,1,RED,true);
 }
 centeredButton(H-100,65,"ZURUECK",INK);
}
static void drawGame(){
 background();
 drawText(mode==ADVENTURE_MODE?"ABENTEUER":mode==ENDLESS_MODE?"ENDLOS":mode==PLUS_MODE?"PLUS":"MINUS",W/2,28,2,INK,true);
 if(mode==ADVENTURE_MODE)drawText("LEVEL "+std::to_string(level)+(isBoss?"  BOSS":"")+"  ZEIT "+std::to_string(std::max(0,60-(int)((SDL_GetTicks()-gameStart)/1000))),W/2,65,1,RED,true);
 else drawText("AUFGABE "+std::to_string(questionIndex+1),W/2,70,1,INK,true);
 int cardW=std::min(W-40,620);
 fillRect((W-cardW)/2,H/2-155,cardW,135,WHITE);outlineRect((W-cardW)/2,H/2-155,cardW,135,PALE);
 drawText(std::to_string(a)+(addition?" + ":" - ")+std::to_string(b)+" = ?",W/2,H/2-105,5,INK,true);
 fillRect(W/2-110,H/2+5,220,62,WHITE);outlineRect(W/2-110,H/2+5,220,62,PURPLE);
 drawText(answerInput+(inputActive&&((SDL_GetTicks()/450)%2==0)?"_":""),W/2,H/2+24,3,BLUE,true);
 drawText(feedback,W/2,H/2+90,2,feedbackCorrect?GREEN:RED,true);
 int kw=(W-60)/3,kh=52,base=H-290;
 const char* nums[]={"1","2","3","4","5","6","7","8","9","LOESCH","0","PRUEFEN"};
 for(int i=0;i<12;i++){int col=i%3,row=i/3;Color c=i==11?GREEN:(i==9?RED:BLUE);button(15+col*(kw+15),base+row*(kh+8),kw,kh,nums[i],c);}
 button(W/2-105,H-65,210,48,"WEITER / PRUEFEN",ORANGE);
}
static void drawResult(){
 background();drawText("RUNDE GESCHAFFT!",W/2,80,3,INK,true);
 drawText("RICHTIG "+std::to_string(correctCount),W/2,190,3,GREEN,true);
 drawText("FEHLER "+std::to_string(wrongCount),W/2,250,3,RED,true);
 drawText("LEVEL "+std::to_string(level)+"  STERNE "+std::to_string(stars),W/2,330,2,INK,true);
 centeredButton(H-180,65,"WEITER",GREEN);
 centeredButton(H-95,65,"HAUPTMENUE",BLUE);
}
static void drawLeaderboard(){
 background();drawText("RANGLISTE",W/2,65,3,INK,true);
 drawText("PLUS: "+std::to_string(bestPlus),W/2,165,2,BLUE,true);
 drawText("MINUS: "+std::to_string(bestMinus),W/2,225,2,GREEN,true);
 drawText("ENDLOS: "+std::to_string(bestEndless),W/2,285,2,PURPLE,true);
 drawText("ABENTEUER: "+std::to_string(bestAdventure),W/2,345,2,ORANGE,true);
 centeredButton(H-100,65,"ZURUECK",INK);
}
static void render(){
 setColor(SKY);SDL_RenderClear(renderer);
 if(screen==DEVICE_PICK)drawDevicePick();
 else if(screen==MENU)drawMenu();
 else if(screen==SETTINGS)drawSettings();
 else if(screen==ADVENTURE_MAP)drawAdventureMap();
 else if(screen==GAME)drawGame();
 else if(screen==RESULT)drawResult();
 else drawLeaderboard();
 SDL_RenderPresent(renderer);
}
static void click(int x,int y){
 if(screen==DEVICE_PICK){
  if(inside(x,y,0,245,W,100))setDevice(MOBILE_LAYOUT);
  else if(inside(x,y,0,370,W,100))setDevice(DESKTOP_LAYOUT);
 }else if(screen==MENU){
  if(layout==MOBILE_LAYOUT){
   if(inside(x,y,25,125,W-50,66)){mode=PLUS_MODE;screen=SETTINGS;}
   else if(inside(x,y,25,205,W-50,66)){mode=MINUS_MODE;screen=SETTINGS;}
   else if(inside(x,y,25,285,W-50,66)){mode=ENDLESS_MODE;screen=SETTINGS;}
   else if(inside(x,y,25,365,W-50,66)){mode=ADVENTURE_MODE;screen=ADVENTURE_MAP;}
   else if(inside(x,y,25,445,W-50,66))screen=LEADERBOARD;
   else if(inside(x,y,25,525,W-50,66))requestFullscreen();
  }else{
   if(inside(x,y,70,150,410,100)){mode=PLUS_MODE;screen=SETTINGS;}
   else if(inside(x,y,520,150,410,100)){mode=MINUS_MODE;screen=SETTINGS;}
   else if(inside(x,y,70,280,410,100)){mode=ENDLESS_MODE;screen=SETTINGS;}
   else if(inside(x,y,520,280,410,100)){mode=ADVENTURE_MODE;screen=ADVENTURE_MAP;}
   else if(inside(x,y,70,420,410,80))screen=LEADERBOARD;
   else if(inside(x,y,520,420,410,80))requestFullscreen();
  }
 }else if(screen==SETTINGS){
  int bw=(W-80)/3;
  if(inside(x,y,20,180,bw,65))numberLimit=10;
  else if(inside(x,y,30+bw,180,bw,65))numberLimit=100;
  else if(inside(x,y,40+2*bw,180,bw,65))numberLimit=1000;
  else if(y>=360&&y<=422){int qW=(W-60)/4;int idx=(x-12)/(qW+8);int q[]={10,20,50,100};if(idx>=0&&idx<4)questionCount=q[idx];}
  else if(y>=500&&y<=570)screen=MENU;
  else if(y>=590&&y<=660)beginGame();
 }else if(screen==ADVENTURE_MAP){
  if(y>=H-100){screen=MENU;return;}
  int nodeCount=std::min(12,level+3);
  for(int i=0;i<nodeCount;i++){int row=i/4,col=i%4;int nx=(row%2==0?55+col*(W-110)/3:W-55-col*(W-110)/3);int ny=150+row*135;if(inside(x,y,nx-30,ny-30,60,60)&&i+1<=level){beginGame();return;}}
 }else if(screen==GAME){
  if(y>=H-290&&y<H-80){
   int kw=(W-60)/3,kh=52;int col=(x-15)/(kw+15),row=(y-(H-290))/(kh+8);int idx=row*3+col;
   if(col>=0&&col<3&&row>=0&&row<4){
    if(idx==9){if(!answerInput.empty())answerInput.pop_back();}
    else if(idx==11)checkAnswer();
    else if(idx==10)answerInput+='0';
    else if(idx>=0&&idx<=8)answerInput+=char('1'+idx);
    focusInput();return;
   }
  }
  if(y>=H-65){if(feedback.empty())checkAnswer();else nextQuestion();}
  else if(y>=H/2+5&&y<=H/2+67)focusInput();
 }else if(screen==RESULT){
  if(y>=H-180&&y<H-115){if(mode==ADVENTURE_MODE){screen=ADVENTURE_MAP;}else beginGame();}
  else if(y>=H-95)screen=MENU;
 }else if(screen==LEADERBOARD){if(y>=H-100)screen=MENU;}
}
static void loop(){
 SDL_Event e;
 while(SDL_PollEvent(&e)){
  if(e.type==SDL_QUIT){emscripten_cancel_main_loop();return;}
  if(e.type==SDL_MOUSEBUTTONDOWN)click(e.button.x,e.button.y);
  if(e.type==SDL_FINGERDOWN){int x=(int)(e.tfinger.x*W),y=(int)(e.tfinger.y*H);click(x,y);}
  if(e.type==SDL_TEXTINPUT&&screen==GAME){for(char c:std::string(e.text.text))if(c>='0'&&c<='9'&&answerInput.size()<5)answerInput+=c;}
  if(e.type==SDL_KEYDOWN){
   if(e.key.keysym.sym==SDLK_BACKSPACE&&!answerInput.empty())answerInput.pop_back();
   if(e.key.keysym.sym==SDLK_RETURN){if(screen==GAME){if(feedback.empty())checkAnswer();else nextQuestion();}}
   if(e.key.keysym.sym==SDLK_F11)requestFullscreen();
   if(e.key.keysym.sym==SDLK_ESCAPE){if(screen==GAME||screen==SETTINGS||screen==ADVENTURE_MAP||screen==LEADERBOARD)screen=MENU;}
  }
 }
 if(screen==GAME&&mode==ADVENTURE_MODE&&60-(int)((SDL_GetTicks()-gameStart)/1000)<=0)endGame();
 render();
}
int main(){
 srand((unsigned)time(nullptr));loadData();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)!=0)return 1;
 window=SDL_CreateWindow("Mathe-Abenteuer 3.0",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1000,700,SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE);
 if(!window)return 1;
 renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
 if(!renderer)renderer=SDL_CreateRenderer(window,-1,0);
 if(!renderer)return 1;
 SDL_RenderSetLogicalSize(renderer,W,H);
 EM_ASM({
  var c=document.querySelector('canvas');
  var m=document.querySelector('meta[name=viewport]');
  if(!m){m=document.createElement('meta');m.name='viewport';document.head.appendChild(m);}
  m.content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover';
  if(c){c.style.display='block';c.style.width='100vw';c.style.height='100dvh';c.style.objectFit='contain';c.style.background='#deefff';c.style.touchAction='manipulation';document.body.style.margin='0';document.body.style.overflow='hidden';}
 });
 emscripten_set_main_loop(loop,0,1);return 0;
}
