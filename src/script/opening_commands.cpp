#include "input/opening_commands.h"
#include "input/opening_script.h"

void OpeningScript::Initialize() {
    using namespace OpeningCommands;

    script.Register<Pair>(kTempo, "bpm");
    script.Register<Track>(kTrack, "bgm");
    script.Register<Number>(kPlay, "play");
    script.Register<Picture>(kPicture, "pic");
    script.Register<RectCommand>(kRectangle, "rect");
    script.Register<Motion>(kX, "x");
    script.Register<Motion>(kY, "y");
    script.Register<Motion>(kU, "u");
    script.Register<Motion>(kV, "v");
    script.Register<Color>(kRed, "r");
    script.Register<Color>(kGreen, "g");
    script.Register<Color>(kBlue, "b");
    script.Register<Color>(kAlpha, "alpha");
    script.Register<Motion>(kScaleX, "sx");
    script.Register<Motion>(kScaleY, "sy");
    script.Register<Motion>(kAngle, "angle");
    script.Register<Pair>(kInterval, "interval");
    script.Register<Number>(kNotify, "notify");
    script.Register<Number>(kEnd, "end");
}
