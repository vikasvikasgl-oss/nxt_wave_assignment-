#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"
#include "GridMapper.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 2 (Best-Fit Circle) and Extra Credit (Best-Fit Ellipse).
//! Allows toggling points on a 20x20 grid, pressing G/g to display the best-fit circle,
//! pressing E/e to display the best-fit ellipse, and pressing C/c to reset the grid.
class MyCanvas : public Canvas
{
public:
    //! Construct Problem 2 canvas with default 400x400 layout.
    MyCanvas();

    //! Virtual destructor.
    virtual ~MyCanvas();

    //! Handle window resize and update the logical-to-canvas grid mapper.
    void reshape(GLuint width, GLuint height) override;

    //! Render the grid, selected points, fitted curve (if any), and status message.
    void display() override;

    //! Handle keyboard shortcuts: G/g (fit circle), E/e (fit ellipse), C/c (clear), ESC (exit).
    void onKeyboard(unsigned char key, int x, int y) override;

    //! Toggle clicked grid point on left mouse button press only.
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void clearFits();
    void runCircleFit();
    void runEllipseFit();

    GridMapper _mapper;
    GridModel _grid;
    CircleFitResult _circleFit;
    EllipseFitResult _ellipseFit;
    std::string _statusMessage;
};

#endif // MyCanvas_h
