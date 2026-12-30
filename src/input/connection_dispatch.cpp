#include "input/connection_matcher.h"

namespace pattern {

const Matcher::StartMethod state_methods[30] = {
    &Matcher::StepOpen,
    &Matcher::StepClose,
    &Matcher::StepLiteral,
    &Matcher::StepLineStart,
    &Matcher::StepLineEnd,
    &Matcher::StepDot,
    &Matcher::StepAccept,
    &Matcher::StepBoundary,
    &Matcher::StepInside,
    &Matcher::StepWordStart,
    &Matcher::StepWordEnd,
    &Matcher::StepBegin,
    &Matcher::StepEnd,
    &Matcher::StepBackRef,
    &Matcher::StepLongSet,
    &Matcher::StepSet,
    &Matcher::StepJump,
    &Matcher::StepFork,
    &Matcher::StepLoop,
    &Matcher::StepGrapheme,
    &Matcher::StepSoftEnd,
    &Matcher::StepRestart,
    &Matcher::StepRepeatDot,
    &Matcher::StepRepeatLiteral,
    &Matcher::StepRepeatSet,
    &Matcher::StepRepeatLongSet,
    &Matcher::StepBackstep,
    &Matcher::StepCondition,
    &Matcher::StepCase,
    &Matcher::StepRecurse
};

bool Matcher::StepRepeatDot() {
    return RepeatAny();
}

}
