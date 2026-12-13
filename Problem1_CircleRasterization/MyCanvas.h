#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridMapper.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 1: Circle Rasterization.
//! Displays a 20x20 grid of gray points, allows click-and-drag circle definition
//! without center snapping, highlights nearest grid points on release, and renders
//! the original circle along with the inner and outer bounding circles.
class MyCanvas : public Canvas
{
public:
    //! Construct Problem 1 canvas with default 400x400 layout.
    MyCanvas();

    //! Virtual destructor.
    virtual ~MyCanvas();

    //! Handle window resize and update the logical-to-canvas grid mapper.
    void reshape(GLuint width, GLuint height) override;

    //! Render the grid, selected points, circles, and any status message.
    void display() override;

    //! Handle keyboard input (ESC exits).
    void onKeyboard(unsigned char key, int x, int y) override;

    //! Handle mouse button down/up for starting and finalizing circle drag.
    void onMouseButton(int button, int state, int x, int y) override;

    //! Update circle radius dynamically while dragging with the left button held.
    void onMouseMotion(int x, int y) override;

private:
    void resetCircleState();
    void updateRadiusFromCanvas(int x, int y);

    GridMapper _mapper;
    GridModel _grid;
    bool _isDragging;
    bool _hasUserCircle;
    bool _isFinalized;
    double _centerGridX;
    double _centerGridY;
    double _radiusGrid;
    std::string _statusMessage;
};

#endif // MyCanvas_h
