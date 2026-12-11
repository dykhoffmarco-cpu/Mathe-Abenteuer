#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

namespace {
struct Question { int a=0, b=0, op=0, answer=0; };
Question q;
int mode=0, numberRange=10, questionLimit=10, indexQ=0, correct=0, wrong=0;
bool checked=false, finished=false;
int lastA=-999999, lastB=-999999, lastOp=-1;
unsigned int seed=0;

int randomInt(int low, int high) {
    if (high <= low) return low;
    return low + std::rand() % (high-low+1);
}
void makeQuestion() {
    for (int tries=0; tries<100; ++tries) {
        int a=randomInt(1, numberRange);
        int b=randomInt(1, numberRange);
        int op=(mode==1) ? 1 : (mode==0 ? 0 : randomInt(0,1));
        if (op==1 && b>a) std::swap(a,b);
        int ans=op==0 ? a+b : a-b;
        if (mode==3 && ans==0) continue; // Adventure: never zero result
        if (a==lastA && b==lastB && op==lastOp) continue;
        q={a,b,op,ans};
        lastA=a; lastB=b; lastOp=op;
        return;
    }
    q={randomInt(1,numberRange),randomInt(1,numberRange),0,0};
    q.answer=q.a+q.b;
}
}

extern "C" {
API void game_init() {
    seed=static_cast<unsigned int>(std::time(nullptr));
    std::srand(seed);
}
API void game_start(int selectedMode, int range, int count) {
    mode=std::max(0,std::min(3,selectedMode));
    numberRange=std::max(10,std::min(1000,range));
    questionLimit=count<=0 ? 0 : std::max(1,std::min(1000,count));
    indexQ=0; correct=0; wrong=0; checked=false; finished=false;
    lastA=-999999; lastB=-999999; lastOp=-1;
    makeQuestion();
}
API int game_a(){return q.a;}
API int game_b(){return q.b;}
API int game_op(){return q.op;}
API int game_answer(){return q.answer;}
API int game_check(int answer) {
    if (checked || finished) return -1;
    checked=true;
    if(answer==q.answer){++correct;return 1;}
    ++wrong;return 0;
}
API int game_next() {
    if(finished) return 0;
    if(!checked) return -1;
    ++indexQ; checked=false;
    if(questionLimit>0 && indexQ>=questionLimit){finished=true;return 0;}
    makeQuestion(); return 1;
}
API int game_checked(){return checked?1:0;}
API int game_finished(){return finished?1:0;}
API int game_correct(){return correct;}
API int game_wrong(){return wrong;}
API int game_index(){return indexQ;}
API int game_limit(){return questionLimit;}
}