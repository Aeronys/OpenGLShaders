#ifndef PARSER_H
#define PARSER_H

#include <vector>
#include <string>

class Parser {
public:
    Parser() {};
    ~Parser() {};

    struct ParsedScene {
        float modelview[16];
        float projection[16];
        int width, height;
        int nb_vertices;
        std::vector<float> vertices;
        int nb_triangles;
        std::vector<unsigned int> indices;
    };

    ParsedScene parse(const char* filename);
};

#endif