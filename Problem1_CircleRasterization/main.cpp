#include "MyCanvas.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for Problem 1: Circle Rasterization
    MyCanvas* canvas = new MyCanvas();
    canvas->create(400, 400, "Articulus - Problem 1: Circle Rasterization");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
