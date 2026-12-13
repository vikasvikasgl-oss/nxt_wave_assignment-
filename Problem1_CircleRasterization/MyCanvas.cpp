#include "MyCanvas.h"
#include "CircleRasterizer.h"
#include "Config.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

MyCanvas::MyCanvas()
    : _mapper(
        static_cast<int>(ArticulusConfig::INITIAL_WINDOW_WIDTH),
        static_cast<int>(ArticulusConfig::INITIAL_WINDOW_HEIGHT))
    , _grid()
    , _isDragging(false)
    , _hasUserCircle(false)
    , _isFinalized(false)
    , _centerGridX(0.0)
    , _centerGridY(0.0)
    , _radiusGrid(0.0)
    , _statusMessage()
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::resetCircleState()
{
    _grid.clear();
    _isDragging = false;
    _hasUserCircle = false;
    _isFinalized = false;
    _centerGridX = 0.0;
    _centerGridY = 0.0;
    _radiusGrid = 0.0;
    _statusMessage.clear();
}

void MyCanvas::updateRadiusFromCanvas(int x, int y)
{
    const Point2D gp = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
    const double dx = gp.x - _centerGridX;
    const double dy = gp.y - _centerGridY;
    _radiusGrid = std::sqrt(dx * dx + dy * dy);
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

    // 1. Background gray points and highlighted blue points.
    drawGrid(_mapper, _grid);

    // 2. Original user circle and (when finalized) inner/outer circles.
    if (_hasUserCircle && _radiusGrid > 0.0) {
        const Point2D centerPx = _mapper.gridToCanvas(_centerGridX, _centerGridY);
        const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridToCanvasLength(_radiusGrid));

        drawCircle(
            static_cast<GLfloat>(centerPx.x),
            static_cast<GLfloat>(centerPx.y),
            radiusPx,
            ArticulusConfig::COLOR_DARK_BLUE_R,
            ArticulusConfig::COLOR_DARK_BLUE_G,
            ArticulusConfig::COLOR_DARK_BLUE_B,
            ArticulusConfig::P1_USER_CIRCLE_WIDTH_PX);

        if (_isFinalized) {
            const std::vector<GridPoint> highlighted = _grid.selectedGridPoints();
            if (!highlighted.empty()) {
                double minDistPx = (std::numeric_limits<double>::max)();
                double maxDistPx = 0.0;
                for (std::size_t i = 0; i < highlighted.size(); ++i) {
                    const Point2D ptPx = _mapper.gridToCanvas(
                        static_cast<double>(highlighted[i].col),
                        static_cast<double>(highlighted[i].row));
                    const double dx = ptPx.x - centerPx.x;
                    const double dy = ptPx.y - centerPx.y;
                    const double d = std::sqrt(dx * dx + dy * dy);
                    minDistPx = (std::min)(minDistPx, d);
                    maxDistPx = (std::max)(maxDistPx, d);
                }

                if (minDistPx > 0.0) {
                    drawCircle(
                        static_cast<GLfloat>(centerPx.x),
                        static_cast<GLfloat>(centerPx.y),
                        static_cast<GLfloat>(minDistPx),
                        ArticulusConfig::COLOR_RED_R,
                        ArticulusConfig::COLOR_RED_G,
                        ArticulusConfig::COLOR_RED_B,
                        ArticulusConfig::P1_BOUND_CIRCLE_WIDTH_PX);
                }
                if (maxDistPx > 0.0) {
                    drawCircle(
                        static_cast<GLfloat>(centerPx.x),
                        static_cast<GLfloat>(centerPx.y),
                        static_cast<GLfloat>(maxDistPx),
                        ArticulusConfig::COLOR_RED_R,
                        ArticulusConfig::COLOR_RED_G,
                        ArticulusConfig::COLOR_RED_B,
                        ArticulusConfig::P1_BOUND_CIRCLE_WIDTH_PX);
                }
            }
        }
    }

    // 3. Status message (for invalid/empty cases).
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
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    _mapper.resize(static_cast<int>(_width), static_cast<int>(_height));

    if (state == GLUT_DOWN) {
        resetCircleState();
        const Point2D gp = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _centerGridX = gp.x;
        _centerGridY = gp.y;
        _radiusGrid = 0.0;
        _isDragging = true;
        _hasUserCircle = true;
        _isFinalized = false;
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        updateRadiusFromCanvas(x, y);
        _isDragging = false;
        _isFinalized = true;

        if (_radiusGrid <= 0.0) {
            _grid.clear();
            _statusMessage = "Zero radius; drag with left mouse button to define a circle.";
            std::cout << "[Problem 1] " << _statusMessage << std::endl;
        } else {
            const std::vector<GridPoint> highlighted =
                CircleRasterizer::rasterize(_centerGridX, _centerGridY, _radiusGrid);
            _grid.setSelectedPoints(highlighted);
            if (highlighted.empty()) {
                _statusMessage = "Circle misses all grid cells; no points highlighted.";
                std::cout << "[Problem 1] " << _statusMessage << std::endl;
            }
        }
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }
    _mapper.resize(static_cast<int>(_width), static_cast<int>(_height));
    updateRadiusFromCanvas(x, y);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    if (key == ArticulusConfig::KEY_ESC) {
        std::exit(0);
    }
}
