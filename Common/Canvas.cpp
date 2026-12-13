#include "Canvas.h"
#include "Config.h"
#include "GridMapper.h"
#include "GridModel.h"
#include <cmath>
#include <vector>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPoint(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue);
}

void Canvas::drawPoint(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircle(
        static_cast<GLfloat>(cx),
        static_cast<GLfloat>(cy),
        static_cast<GLfloat>(radius),
        red,
        green,
        blue,
        ArticulusConfig::DEFAULT_LINE_WIDTH_PX);
}

void Canvas::drawCircle(GLfloat cx, GLfloat cy, GLfloat radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircle(cx, cy, radius, red, green, blue, ArticulusConfig::DEFAULT_LINE_WIDTH_PX);
}

void Canvas::drawCircle(
    GLfloat cx, GLfloat cy, GLfloat radius,
    GLubyte red, GLubyte green, GLubyte blue,
    GLfloat lineWidth)
{
    if (radius <= 0.0f) {
        return;
    }

    GLfloat prevLineWidth = ArticulusConfig::DEFAULT_LINE_WIDTH_PX;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);
    glLineWidth(lineWidth);

    const int numSlices = ArticulusConfig::CIRCLE_SEGMENTS;
    const double deltaAngle = 2.0 * ArticulusConfig::PI / static_cast<double>(numSlices);
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    double angle = 0.0;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        const GLfloat vx = cx + 0.5f + radius * static_cast<GLfloat>(std::cos(angle));
        const GLfloat vy = glY + 0.5f + radius * static_cast<GLfloat>(std::sin(angle));
        glVertex2f(vx, vy);
    }
    glEnd();

    glLineWidth(prevLineWidth);
}

void Canvas::drawEllipse(
    GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, GLfloat angleRad,
    GLubyte red, GLubyte green, GLubyte blue,
    GLfloat lineWidth)
{
    if (rx <= 0.0f || ry <= 0.0f) {
        return;
    }

    GLfloat prevLineWidth = ArticulusConfig::DEFAULT_LINE_WIDTH_PX;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);
    glLineWidth(lineWidth);

    const int numSlices = ArticulusConfig::ELLIPSE_SEGMENTS;
    const double deltaAngle = 2.0 * ArticulusConfig::PI / static_cast<double>(numSlices);
    const double cosTheta = std::cos(static_cast<double>(angleRad));
    const double sinTheta = std::sin(static_cast<double>(angleRad));
    const double heightD = static_cast<double>(_height);

    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    double t = 0.0;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const double lx = static_cast<double>(rx) * std::cos(t);
        const double ly = static_cast<double>(ry) * std::sin(t);
        const double px = static_cast<double>(cx) + lx * cosTheta - ly * sinTheta;
        const double py = static_cast<double>(cy) + lx * sinTheta + ly * cosTheta;
        const GLfloat vx = static_cast<GLfloat>(px) + 0.5f;
        const GLfloat vy = static_cast<GLfloat>(heightD - py) + 0.5f;
        glVertex2f(vx, vy);
    }
    glEnd();

    glLineWidth(prevLineWidth);
}

void Canvas::drawGrid(const GridMapper& mapper, const GridModel& grid)
{
    for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            const Point2D pos = mapper.gridToCanvas(static_cast<double>(c), static_cast<double>(r));
            drawPoint(
                static_cast<GLfloat>(pos.x),
                static_cast<GLfloat>(pos.y),
                ArticulusConfig::COLOR_GRAY_R,
                ArticulusConfig::COLOR_GRAY_G,
                ArticulusConfig::COLOR_GRAY_B);
        }
    }

    const std::vector<GridPoint> selected = grid.selectedGridPoints();
    for (std::size_t i = 0; i < selected.size(); ++i) {
        const Point2D pos = mapper.gridToCanvas(
            static_cast<double>(selected[i].col),
            static_cast<double>(selected[i].row));
        drawPoint(
            static_cast<GLfloat>(pos.x),
            static_cast<GLfloat>(pos.y),
            ArticulusConfig::COLOR_BLUE_R,
            ArticulusConfig::COLOR_BLUE_G,
            ArticulusConfig::COLOR_BLUE_B);
    }
}

void Canvas::drawText(GLfloat x, GLfloat y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue)
{
    if (text.empty() || _width == 0 || _height == 0) {
        return;
    }
    GLfloat glY = static_cast<GLfloat>(_height) - y;
    if (glY < 1.0f) {
        glY = 1.0f;
    }
    if (x < 0.0f) {
        x = 0.0f;
    }
    glColor3ub(red, green, blue);
    glRasterPos2f(x, glY);
    for (std::size_t i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, static_cast<unsigned char>(text[i]));
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    if (width == 0 || height == 0) {
        return;
    }
    _width = width;
    _height = height;
    glViewport(0, 0, static_cast<GLsizei>(_width), static_cast<GLsizei>(_height));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<GLdouble>(_width), 0.0, static_cast<GLdouble>(_height));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    const GLfloat backColor[4] = {
        static_cast<GLfloat>(ArticulusConfig::COLOR_BG_R) / 255.0f,
        static_cast<GLfloat>(ArticulusConfig::COLOR_BG_G) / 255.0f,
        static_cast<GLfloat>(ArticulusConfig::COLOR_BG_B) / 255.0f,
        1.0f
    };
    _width = width;
    _height = height;
    glutInitWindowSize(static_cast<int>(_width), static_cast<int>(_height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(ArticulusConfig::POINT_SIZE_PX);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(ArticulusConfig::DEFAULT_LINE_WIDTH_PX);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
