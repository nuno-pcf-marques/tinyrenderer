#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cmath>
#include "tgaimage.h"

struct Vertex {
    double x;
    double y;
    double z;
};

struct Triangle {
    int v1_index;
    int v2_index;
    int v3_index;
};

static inline std::vector<std::string> split(std::string s, const std::string& delimiter) {
    std::vector<std::string> tokens;
    size_t pos = 0;
    std::string token;
    while ((pos = s.find(delimiter)) != std::string::npos) {
        token = s.substr(0, pos);
        tokens.push_back(token);
        s.erase(0, pos + delimiter.length());
    }
    tokens.push_back(s);

    return tokens;
}

class Model {
    public:
        Model (const std::string &in_file_path) {
            std::ifstream file(in_file_path, std::ios::binary);

            if (!file.is_open()) {
                std::cerr << "failed to open file" << "\n";
            }

            std::string line;
            while (std::getline(file, line)) {
                if (!line.empty()) {
                    // I think we can also optimize this, but let's leave that for later
                    auto arguments = split(line, " ");
                    if (!arguments.empty()) {
                        std::string cmd = arguments[0];
                        std::vector<std::string> params(arguments.begin() + 1, arguments.end());
                        parse_cmd(cmd, params);
                    }
                }
            }
        };

        const std::vector<Vertex> &get_vertexes() const {
            return m_vertexes;
        }

        const std::vector<Triangle> &get_triangles() const {
            return m_triangles;
        }
    private:
        std::vector<Vertex> m_vertexes;
        std::vector<Triangle> m_triangles;

        void parse_cmd(const std::string &cmd, const std::vector<std::string> &params) {
            if (cmd == "v") {
                m_vertexes.push_back(Vertex{std::stod(params[0]), std::stod(params[1]), std::stod(params[2])});
            } else if (cmd == "f") {
                std::vector<std::string> vertex_indexes;
                for (auto v = params.begin(); v < params.end(); v++) {
                    // We can optimize this, we don't need the whole vector
                    vertex_indexes.push_back(split(*v, "/")[0]);
                }
                m_triangles.push_back(Triangle{std::stoi(vertex_indexes[0]), std::stoi(vertex_indexes[1]), std::stoi(vertex_indexes[2])});
            }
            return;
        }
};