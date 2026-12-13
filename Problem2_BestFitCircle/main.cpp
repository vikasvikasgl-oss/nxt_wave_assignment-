#include "Config.h"
#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(
        ArticulusConfig::INITIAL_WINDOW_WIDTH,
        ArticulusConfig::INITIAL_WINDOW_HEIGHT,
        "Problem 2 - Best-Fit Circle & Ellipse");
    glutMainLoop();
    return 0;
}
