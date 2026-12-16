#include <cmath>
#include <cstdlib>
#include <iostream>
#include "tgaimage.h"
#include "model.h"

#define HOMEWORK 1

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

struct Pixel {
    int x;
    int y;
};

void paint_line(Pixel start_point, Pixel end_point, const TGAColor& color, TGAImage& buffer) {
    bool transpose = std::abs(end_point.y - start_point.y) >= std::abs(end_point.x - start_point.y);

    // transpose
    if (transpose) {
        std::swap(start_point.x, start_point.y);
        std::swap(end_point.x, end_point.y);
    }

    // swap endpoints
    if (end_point.x <= start_point.x) {
        std::swap(start_point, end_point);
    }

    for (int x = start_point.x; x <= end_point.x; x++) {
        auto t = static_cast<double>(x - start_point.x) / (end_point.x - start_point.x);
        auto y = std::round(start_point.y + t * (end_point.y - start_point.y));

        if (transpose) {
            buffer.set(y, x, color);
        } else {
            buffer.set(x, y, color);
        }
    }
}

void paint_triangle(Pixel vertex_1, Pixel vertex_2, Pixel vertex_3, const TGAColor &color, TGAImage &buffer) {
    paint_line(vertex_1, vertex_2, color, buffer);
    paint_line(vertex_2, vertex_3, color, buffer);
    paint_line(vertex_1, vertex_3, color, buffer);
}

Pixel vertex_to_pixel(const Vertex &v, int width, int height) {
    int x = std::round((v.x + 1) * width  / 2);
    int y = std::round((v.y + 1) * height / 2);
  
    return Pixel{x, y};
};

void draw_triangle(const Triangle &triangle, const Model &model, const TGAColor &color, TGAImage &buffer) {
    auto vertexes = model.get_vertexes();
    auto vertex_1 = vertex_to_pixel(vertexes[triangle.v1_index - 1], buffer.width(), buffer.height());
    auto vertex_2 = vertex_to_pixel(vertexes[triangle.v2_index - 1], buffer.width(), buffer.height());
    auto vertex_3 = vertex_to_pixel(vertexes[triangle.v3_index - 1], buffer.width(), buffer.height());

    paint_triangle(vertex_1, vertex_2, vertex_3, color, buffer);
}

int main(int argc, char** argv) {
    constexpr int width  = 1200;
    constexpr int height = 1200;
    TGAImage framebuffer(width, height, TGAImage::RGB);

#if defined (HOMEWORK)
    if (argc > 1) {
        Model model(argv[1]);
    
        auto triangles = model.get_triangles();
        for (auto v = triangles.begin(); v < triangles.end(); v++) {
            draw_triangle(*v, model, red, framebuffer);
        }
    } else {
        std::cerr << "no image provided for homework :P" << "\n";
        return 1;
    }
#else
    int ax =  7, ay =  3;
    int bx = 12, by = 37;
    int cx = 62, cy = 53;
    
    framebuffer.set(ax, ay, white);
    framebuffer.set(bx, by, white);
    framebuffer.set(cx, cy, white);
#endif 

    framebuffer.write_tga_file("framebuffer.tga");
}

