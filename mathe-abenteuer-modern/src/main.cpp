#include <emscripten.h>
#include <cstdlib>
#include <ctime>
#include <algorithm>

static int mode=0, limitValue=10, questionLimit=10, indexQ=0, correct=0, wrong=0;
static int x=1,y=1,answer=2,levelNo=1,stars=0,secondsLeft=60;
static int previousX=-1,previousY=-1;
static bool plus=true, checked=false, finished=false;
static double startedAt=0;
static int randomInt(int n){ return n>0?std::rand()%n:0; }
static double nowSeconds(){ return emscripten_get_now()/1000.0; }
static void makeQuestion(){
  checked=false;
  int maxN=mode==3?std::min(1000,10+(levelNo-1)*10):limitValue;
  do {
    plus = mode==0 || (mode==2 && randomInt(2)==0) || (mode==3 && levelNo%2==1);
    if(plus){ x=1+randomInt(std::max(2,maxN-1)); y=1+randomInt(std::max(1,maxN-x)); answer=x+y; }
    else { x=1+randomInt(std::max(1,maxN)); y=randomInt(x+1); answer=x-y; }
  } while(x==previousX && y==previousY);
  previousX=x; previousY=y;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void game_init(){ std::srand((unsigned)std::time(nullptr)); }
EMSCRIPTEN_KEEPALIVE void game_start(int m,int lim,int count){ mode=m;limitValue=lim;questionLimit=count;indexQ=0;correct=wrong=0;finished=false;secondsLeft=60;previousX=previousY=-1;startedAt=nowSeconds();makeQuestion(); }
EMSCRIPTEN_KEEPALIVE int game_a(){return x;}
EMSCRIPTEN_KEEPALIVE int game_b(){return y;}
EMSCRIPTEN_KEEPALIVE int game_is_plus(){return plus?1:0;}
EMSCRIPTEN_KEEPALIVE int game_checked(){return checked?1:0;}
EMSCRIPTEN_KEEPALIVE int game_finished(){return finished?1:0;}
EMSCRIPTEN_KEEPALIVE int game_correct(){return correct;}
EMSCRIPTEN_KEEPALIVE int game_wrong(){return wrong;}
EMSCRIPTEN_KEEPALIVE int game_index(){return indexQ+1;}
EMSCRIPTEN_KEEPALIVE int game_level(){return levelNo;}
EMSCRIPTEN_KEEPALIVE int game_stars(){return stars;}
EMSCRIPTEN_KEEPALIVE int game_boss(){return mode==3 && levelNo%5==0;}
EMSCRIPTEN_KEEPALIVE int game_seconds(){ if(mode!=3)return 60; int remain=60-(int)(nowSeconds()-startedAt);secondsLeft=std::max(0,remain);if(!secondsLeft)finished=true;return secondsLeft; }
EMSCRIPTEN_KEEPALIVE int game_check(int entered){ if(checked||finished)return -1;checked=true;if(entered==answer){++correct;return 1;}++wrong;return 0; }
EMSCRIPTEN_KEEPALIVE int game_solution(){return answer;}
EMSCRIPTEN_KEEPALIVE int game_next(){ if(!checked||finished)return 0;++indexQ;int count=mode==3?(game_boss()?5:10):questionLimit;if(mode!=2&&indexQ>=count){finished=true;if(mode==3){++levelNo;stars+=correct>=count-1?3:1;}return 0;}makeQuestion();return 1; }
EMSCRIPTEN_KEEPALIVE int game_mode(){return mode;}
}
