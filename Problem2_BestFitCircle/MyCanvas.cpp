#include "MyCanvas.h"
#include "Config.h"
#include <cstdlib>
#include <iostream>
#include <vector>

MyCanvas::MyCanvas()
    : _mapper(
        static_cast<int>(ArticulusConfig::INITIAL_WINDOW_WIDTH),
        static_cast<int>(ArticulusConfig::INITIAL_WINDOW_HEIGHT))
    , _grid()
    , _circleFit()
    , _ellipseFit()
    , _statusMessage()
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::clearFits()
{
    _circleFit = CircleFitResult();
    _ellipseFit = EllipseFitResult();
}

void MyCanvas::runCircleFit()
{
    clearFits();
    const std::vector<Point2D> pts = _grid.selectedPoints();
    _circleFit = CircleFitter::fit(pts);
    if (_circleFit.valid) {
        _statusMessage.clear();
        std::cout << "[Problem 2] Fitted circle: center=("
                  << _circleFit.centerX << ", " << _circleFit.centerY
                  << "), radius=" << _circleFit.radius
                  << ", geometricSSE=" << _circleFit.geometricSse << std::endl;
    } else {
        _statusMessage = _circleFit.message;
        std::cout << "[Problem 2] Circle fit rejected: " << _statusMessage << std::endl;
    }
}

void MyCanvas::runEllipseFit()
{
    clearFits();
    const std::vector<Point2D> pts = _grid.selectedPoints();
    _ellipseFit = EllipseFitter::fit(pts);
    if (_ellipseFit.valid) {
        _statusMessage.clear();
        std::cout << "[Problem 2] Fitted ellipse: center=("
                  << _ellipseFit.centerX << ", " << _ellipseFit.centerY
                  << "), semiAxes=(" << _ellipseFit.radiusX << ", " << _ellipseFit.radiusY
                  << "), angleRad=" << _ellipseFit.angleRad << std::endl;
    } else {
        _statusMessage = _ellipseFit.message;
        std::cout << "[Problem 2] Ellipse fit rejected: " << _statusMessage << std::endl;
    }
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.resize(static_cast<int>(_width), static_cast<int>(_height));
}

void MyCanvas::display()
{
    _mapper.resize(static_cast<int>(_width), static_cast<int>(_height));
    clear();

    // 1. Background gray points and selected blue points.
    drawGrid(_mapper, _grid);

    // 2. Fitted circle or fitted ellipse.
    if (_circleFit.valid) {
        const Point2D centerPx = _mapper.gridToCanvas(_circleFit.centerX, _circleFit.centerY);
        const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridToCanvasLength(_circleFit.radius));
        drawCircle(
            static_cast<GLfloat>(centerPx.x),
            static_cast<GLfloat>(centerPx.y),
            radiusPx,
            ArticulusConfig::COLOR_RED_R,
            ArticulusConfig::COLOR_RED_G,
            ArticulusConfig::COLOR_RED_B,
            ArticulusConfig::P2_FIT_CIRCLE_WIDTH_PX);
    } else if (_ellipseFit.valid) {
        const Point2D centerPx = _mapper.gridToCanvas(_ellipseFit.centerX, _ellipseFit.centerY);
        const GLfloat rxPx = static_cast<GLfloat>(_mapper.gridToCanvasLength(_ellipseFit.radiusX));
        const GLfloat ryPx = static_cast<GLfloat>(_mapper.gridToCanvasLength(_ellipseFit.radiusY));
        drawEllipse(
            static_cast<GLfloat>(centerPx.x),
            static_cast<GLfloat>(centerPx.y),
            rxPx,
            ryPx,
            static_cast<GLfloat>(_ellipseFit.angleRad),
            ArticulusConfig::COLOR_ELLIPSE_R,
            ArticulusConfig::COLOR_ELLIPSE_G,
            ArticulusConfig::COLOR_ELLIPSE_B,
            ArticulusConfig::P2_FIT_ELLIPSE_WIDTH_PX);
    }

    // 3. Status message for invalid input.
    if (!_statusMessage.empty()) {
        drawText(
            ArticulusConfig::STATUS_TEXT_X_PX,
            static_cast<GLfloat>(_height) - ArticulusConfig::STATUS_TEXT_BOTTOM_MARGIN_PX,
            _statusMessage,
            ArticulusConfig::COLOR_STATUS_ERROR_R,
            ArticulusConfig::COLOR_STATUS_ERROR_G,
            ArticulusConfig::COLOR_STATUS_ERROR_B);
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    _mapper.resize(static_cast<int>(_width), static_cast<int>(_height));
    int col = -1;
    int row = -1;
    if (_mapper.pickGridPoint(static_cast<double>(x), static_cast<double>(y), col, row)) {
        _grid.toggle(col, row);
        clearFits();
        _statusMessage.clear();
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        runCircleFit();
        refresh();
        break;
    case 'e':
    case 'E':
        runEllipseFit();
        refresh();
        break;
    case 'c':
    case 'C':
        _grid.clear();
        clearFits();
        _statusMessage.clear();
        refresh();
        break;
    case ArticulusConfig::KEY_ESC:
        std::exit(0);
        break;
    default:
        break;
    }
}
