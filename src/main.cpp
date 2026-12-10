#include <cstdlib>
#include <ctime>
#include <emscripten/emscripten.h>

namespace {
int gameMode = 0;       // 0 plus, 1 minus, 2 endless, 3 adventure, 4 timed
int maxNumber = 10;
int questionLimit = 10;
int questionCount = 0;
int currentLevel = 1;
int score = 0;
int a = 0, b = 0, operation = 0, answer = 0;
int previousA = -1, previousB = -1, previousOperation = -1;
bool hasAnswered = false;
bool randomSeeded = false;
}

extern "C" {

EMSCRIPTEN_KEEPALIVE
void start_game(int selectedMode, int numberRange, int questions, int selectedLevel) {
    if (!randomSeeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        randomSeeded = true;
    }

    gameMode = selectedMode;
    maxNumber = numberRange < 1 ? 10 : numberRange;
    questionLimit = questions < 1 ? 10 : questions;
    currentLevel = selectedLevel < 1 ? 1 : selectedLevel;
    questionCount = 0;
    score = 0;
    previousA = previousB = previousOperation = -1;
    hasAnswered = false;
}


EMSCRIPTEN_KEEPALIVE
void generate_question() {
    int tries = 0;

    do {
        a = std::rand() % (maxNumber + 1);
        b = std::rand() % (maxNumber + 1);

        if (gameMode == 0) {
            operation = 0;
        } else if (gameMode == 1) {
            operation = 1;
        } else {
            operation = std::rand() % 2;
        }

        // Bei Minus darf das Ergebnis nicht 0 sein.
        if (operation == 1) {
            if (a == b) {
                ++tries;
                continue;
            }

            if (b > a) {
                int temp = a;
                a = b;
                b = temp;
            }
        }

        // Bei Plus sollen ebenfalls keine Null-Ergebnisse entstehen.
        if (a + b == 0) {
            ++tries;
            continue;
        }

    } while (
        (a == previousA && b == previousB &&
         operation == previousOperation) ||
        (operation == 1 && a == b) ||
        tries >= 100
    );

    previousA = a;
    previousB = b;
    previousOperation = operation;

    answer = operation == 0 ? a + b : a - b;
    hasAnswered = false;
    ++questionCount;
}


EMSCRIPTEN_KEEPALIVE int get_number_a() { return a; }
EMSCRIPTEN_KEEPALIVE int get_number_b() { return b; }
EMSCRIPTEN_KEEPALIVE int get_operation() { return operation; }
EMSCRIPTEN_KEEPALIVE int get_score() { return score; }
EMSCRIPTEN_KEEPALIVE int get_question_count() { return questionCount; }
EMSCRIPTEN_KEEPALIVE int get_question_limit() { return questionLimit; }
EMSCRIPTEN_KEEPALIVE int get_level() { return currentLevel; }

EMSCRIPTEN_KEEPALIVE
int check_answer(int userAnswer) {
    if (hasAnswered) return -1;
    hasAnswered = true;
    if (userAnswer == answer) {
        score += 10;
        return 1;
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE
int get_finished() {
    if (gameMode == 2 || gameMode == 4) return 0;
    return questionCount >= questionLimit ? 1 : 0;
}

}
