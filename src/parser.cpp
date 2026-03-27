#include <exception>
#include <fstream>
#include <iostream>

#include "parser.h"
using namespace std;

Parser::ParsedScene Parser::parse(const char* filename)
{

    ifstream file(filename);
    ParsedScene scene;

    if (!file.is_open())
    {
        cout << "Failed to open file " << filename << endl;
        return ParsedScene();
    }
    try
    {
        // Parse modelview matrix
        for (int i = 0; i < 16; i++)
        {
            file >> scene.modelview[i];
        }

        // Parse projection matrix
        for (int i = 0; i < 16; i++)
        {
            file >> scene.projection[i];
        }

        // Parse width and height
        file >> scene.width >> scene.height;

        // Parse number of vertices
        file >> scene.nb_vertices;

        // Parse vertices
        scene.vertices.resize(scene.nb_vertices * 3);
        for (int i = 0; i < scene.nb_vertices; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                file >> scene.vertices[i*3+j];
            }
        }

        // Parse number of triangles
        file >> scene.nb_triangles;

        // Parse indices
        scene.indices.resize(scene.nb_triangles * 3);
        for (int i = 0; i < scene.nb_triangles; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                file >> scene.indices[i*3+j];
            }
        }
        cout << "Parsed scene successfully with " << scene.nb_vertices << " vertices, " << scene.nb_triangles << " triangles" << endl;
    }
    catch(const exception& e)
    {
        cout << "Error parsing file " << filename << ": " << e.what() << endl;
        return ParsedScene();
    }
    
    return scene;
}