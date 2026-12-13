#include "MyCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for Problem 2: Best-Fit Circle (+ extra-credit Best-Fit Ellipse)
    MyCanvas* canvas = new MyCanvas();
    canvas->create(400, 400, "Articulus - Problem 2: Best-Fit Circle");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
