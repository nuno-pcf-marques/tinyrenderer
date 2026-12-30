#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <algorithm>
#include <vector>
#include "tgaimage.h"
#include "model.h"
#include "mat.h"
#include "vec.h"

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

mat<4, 4> ModelView, Viewport, Perspective; 

struct Pixel {
    int x;
    int y;
    double depth;
};

struct BoundingBox {
    Pixel top_left;
    Pixel bottom_right;
};

std::ostream& operator<<(std::ostream& os, const Pixel& p)
{
    return os << "x: "<< p.x << " y: " << p.y;
}

BoundingBox get_bounding_box(const std::vector<Pixel> pixels) {
    BoundingBox b_box {pixels[0], pixels[0]};
    for (const auto p : pixels) {
        b_box.top_left.x = b_box.top_left.x < p.x ? b_box.top_left.x : p.x;
        b_box.top_left.y = b_box.top_left.y > p.y ? b_box.top_left.y : p.y;
        
        b_box.bottom_right.x = b_box.bottom_right.x > p.x ? b_box.bottom_right.x : p.x;
        b_box.bottom_right.y = b_box.bottom_right.y < p.y ? b_box.bottom_right.y : p.y;
    }
    
    return b_box;
}

void viewport(const int x, const int y, const int width, const int height) {
    Viewport = mat<4,4> {vec4{width / 2.0, 0, 0, x + width / 2.0},
                        vec4{0, height / 2.0, 0, y + height / 2.0},
                        vec4{0, 0, 1, 0},
                        vec4{0, 0, 0, 1}};
}

void perspective(const double f) {
    Perspective = mat<4,4> {vec4{1, 0, 0, 0},
                            vec4{0, 1, 0, 0},
                            vec4{0, 0, 1, 0},
                            vec4{0, 0, -1 / f, 1}};
}

void modelview(const vec3& eye, const vec3& center, const vec3&up) {
    vec3 n = (eye - center).normalize();
    vec3 l = cross(up, n).normalize();
    vec3 m = cross(n, l);

    ModelView = mat<4,4>{vec4{l.x(), l.y(), l.z(), 0},
                         vec4{m.x(), m.y(), m.z(), 0},
                         vec4{n.x(), n.y(), n.z(), 0},
                         vec4{0, 0, 0, 1}
        }  *    mat<4,4>{vec4{1, 0, 0, -center.x()},
                         vec4{0, 1, 0, -center.y()},
                         vec4{0, 0, 1, -center.z()},
                         vec4{0, 0, 0, 1}};
}

void paint_line(Pixel start_point, Pixel end_point, const TGAColor& color, TGAImage& buffer) {
    if (start_point.x == end_point.x && start_point.y == end_point.y) {
        buffer.set(start_point.x, start_point.y, color);
        return;
    }

    const bool transpose = std::abs(end_point.y - start_point.y) > std::abs(end_point.x - start_point.x);

    if (transpose) {
        std::swap(start_point.x, start_point.y);
        std::swap(end_point.x, end_point.y);
    }

    if (end_point.x < start_point.x) {
        std::swap(start_point, end_point);
    }

    const double slope = static_cast<double>(end_point.y - start_point.y) / (end_point.x - start_point.x);

    for (int x = start_point.x; x <= end_point.x; x++) {
        const int y = static_cast<int>(std::lround(start_point.y + slope * (x - start_point.x)));

        if (transpose) {
            buffer.set(y, x, color);
        } else {
            buffer.set(x, y, color);
        }
    }
}

double signed_triangle_area(const Pixel &vertex_1, const Pixel &vertex_2, const Pixel &vertex_3) {
    return .5 * ((vertex_2.y - vertex_1.y) * (vertex_2.x + vertex_1.x)
               + (vertex_3.y - vertex_2.y) * (vertex_3.x + vertex_2.x)
               + (vertex_1.y - vertex_3.y) * (vertex_1.x + vertex_3.x));
}

void rasterize(const Pixel &vertex_1, const Pixel &vertex_2, const Pixel &vertex_3, const TGAColor &color, std::vector<double> &depth_buffer, TGAImage &buffer) {
    auto box = get_bounding_box(std::vector<Pixel>{vertex_1, vertex_2, vertex_3});
    double total_area = signed_triangle_area(vertex_1, vertex_2, vertex_3);
    if (total_area<1) return;

#pragma omp parallel for
    for (auto y = box.top_left.y; y >= box.bottom_right.y; y--) {
        for (auto x = box.top_left.x; x <= box.bottom_right.x; x++) {
            auto alpha = signed_triangle_area({x, y}, vertex_2, vertex_3) / total_area;
            auto beta  = signed_triangle_area({x, y}, vertex_3, vertex_1) / total_area;
            auto gamma = signed_triangle_area({x, y}, vertex_1, vertex_2) / total_area;

            if (alpha >= 0 && beta >= 0 && gamma >= 0) {
                double depth = alpha * vertex_1.depth + beta * vertex_2.depth + gamma * vertex_3.depth;
                if (depth_buffer[x + y * buffer.width()] <= depth) {
                    depth_buffer[x + y * buffer.width()] = depth;
                    buffer.set(x, y, color);
                }
            }
        }
    }
}

void draw_triangle(const Triangle &triangle, const Model &model, const TGAColor &color, std::vector<double> &depth_buffer, TGAImage &buffer) {
    const auto& vertexes = model.get_vertexes();
    auto vertex_1 = Viewport * Perspective * ModelView * vec4{vertexes[triangle.v1_index - 1].x(), vertexes[triangle.v1_index - 1].y(), vertexes[triangle.v1_index - 1].z(), 1};
    auto vertex_2 = Viewport * Perspective * ModelView * vec4{vertexes[triangle.v2_index - 1].x(), vertexes[triangle.v2_index - 1].y(), vertexes[triangle.v2_index - 1].z(), 1};
    auto vertex_3 = Viewport * Perspective * ModelView * vec4{vertexes[triangle.v3_index - 1].x(), vertexes[triangle.v3_index - 1].y(), vertexes[triangle.v3_index - 1].z(), 1};

    rasterize(Pixel{static_cast<int> (std::round(vertex_1.x() / vertex_1.w())), static_cast<int> (std::round(vertex_1.y() / vertex_1.w())), vertex_1.z() / vertex_1.w()}, 
              Pixel{static_cast<int> (std::round(vertex_2.x() / vertex_2.w())), static_cast<int> (std::round(vertex_2.y() / vertex_2.w())), vertex_2.z() / vertex_2.w()}, 
              Pixel{static_cast<int> (std::round(vertex_3.x() / vertex_3.w())), static_cast<int> (std::round(vertex_3.y() / vertex_3.w())), vertex_3.z() / vertex_3.w()}, 
              color, depth_buffer, buffer);
}

int main(int argc, char** argv) {
    constexpr int width  = 800;
    constexpr int height = 800;
    constexpr vec3    eye{-1,0,0}; // camera position
    constexpr vec3    center{0,0,0};  // camera direction
    constexpr vec3    up{0,1,0};  // camera up vector

    modelview(eye, center, up);
    perspective((eye-center).length());
    viewport(width/16, height/16, width*7/8, height*7/8);
    
    TGAImage framebuffer(width, height, TGAImage::RGB);
    std::vector<double> depth_buffer(width*height, -std::numeric_limits<double>::max());

    if (argc > 1) {
        Model model(argv[1]);

        auto triangles = model.get_triangles();
        int count = 0;
        for (auto v = triangles.begin(); v < triangles.end(); v++) {
            TGAColor color;
            if (count % 5 == 0) {
                color = white;
            } else if (count % 5 == 1) {
                color = yellow;
            } else if (count % 5 == 2) {
                color = red;
            } else if (count % 5 == 3) {
                color = blue;
            } else if (count % 5 == 4) {
                color = green;
            }
            draw_triangle(*v, model, color, depth_buffer, framebuffer);
            count++;
        }
    } else {
        std::cerr << "no image provided" << "\n";
        return 1;
    }

    framebuffer.write_tga_file("framebuffer.tga");
}

