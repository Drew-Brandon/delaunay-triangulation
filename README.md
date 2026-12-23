# Delaunay Triangulation
A project I did for Graph Theory at WSU. This is an implementation of the Delaunay triangulation algorithm within the Godot game engine.

# How to Run
To build, you will need a C++ compiler and will have to run the included SConstruct file with the command `scons api_version=4.x` in the project's root directory. If you are unable to build the extension, Godot's section on compiling C++ plugins might be helpful: https://docs.godotengine.org/en/latest/tutorials/scripting/cpp/gdextension_cpp_example.html#compiling-the-plugin

# Sources Used:
* Computing constrained delaunay triangulations: http://www.geom.uiuc.edu/~samuelp/del_project.html#algorithms
* Primitives for the manipulation of general subdivisions and the computation of Voronoi: https://dl.acm.org/doi/10.1145/282918.282923
* Delaunay Triangulation and Voronoi Diagram: https://cartography-playground.gitlab.io/playgrounds/triangulation-delaunay-voronoi-diagram/
