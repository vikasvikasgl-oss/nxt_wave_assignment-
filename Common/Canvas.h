#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

class GridMapper;
class GridModel;

//! Canvas represents a 2D window with built-in support for drawing points, circles, ellipses, and text,
//! as well as receiving and processing window refresh, window resize, mouse input, motion, and keyboard events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events. Ignores zero-sized dimensions.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    virtual void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process mouse drag (motion while a button is pressed) events.
    //! Default implementation does nothing.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified integer location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a point on the canvas at the specified floating-point location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified integer location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle at a floating-point location and radius using the current default line width.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLfloat cx, GLfloat cy, GLfloat radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle at a floating-point location and radius with an explicit line width.
    //! Restores the previous OpenGL line width after drawing.
    //! \param cx           Circle center X coordinate in pixels.
    //! \param cy           Circle center Y coordinate in pixels.
    //! \param radius       Circle radius in pixels.
    //! \param red          Red component of the RGB color (0-255).
    //! \param green        Green component of the RGB color (0-255).
    //! \param blue         Blue component of the RGB color (0-255).
    //! \param lineWidth    Stroke width in pixels.
    void drawCircle(
        GLfloat cx, GLfloat cy, GLfloat radius,
        GLubyte red, GLubyte green, GLubyte blue,
        GLfloat lineWidth);
    //! Draw a rotated ellipse at a floating-point location with an explicit line width.
    //! Restores the previous OpenGL line width after drawing.
    //! \param cx           Ellipse center X coordinate in pixels.
    //! \param cy           Ellipse center Y coordinate in pixels.
    //! \param rx           Semi-axis length along local X axis in pixels.
    //! \param ry           Semi-axis length along local Y axis in pixels.
    //! \param angleRad     Rotation angle in canvas space (radians, X-right Y-down).
    //! \param red          Red component of the RGB color (0-255).
    //! \param green        Green component of the RGB color (0-255).
    //! \param blue         Blue component of the RGB color (0-255).
    //! \param lineWidth    Stroke width in pixels.
    void drawEllipse(
        GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, GLfloat angleRad,
        GLubyte red, GLubyte green, GLubyte blue,
        GLfloat lineWidth);
    //! Draw all 20x20 gray background grid points followed by selected blue points.
    //! \param mapper   Coordinate mapper from grid space to canvas pixels.
    //! \param grid     Selection state of the 20x20 grid.
    void drawGrid(const GridMapper& mapper, const GridModel& grid);
    //! Draw bitmap text at canvas coordinates (x, y) using GLUT bitmap font.
    //! \param x        Left baseline X coordinate in pixels.
    //! \param y        Baseline Y coordinate in pixels (top-down canvas coordinates).
    //! \param text     ASCII string to render.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawText(GLfloat x, GLfloat y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
