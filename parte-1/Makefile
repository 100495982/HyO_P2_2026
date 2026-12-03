# Builds the executable of part 1 in this directory.
# C++20, optimisation level 2 and all warnings enabled.
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -pedantic
# Source files to compile; the headers are listed so that any change to them
# triggers a rebuild.
SOURCES = main.cpp grafo.cpp
HEADERS = abierta.hpp busqueda.hpp cerrada.hpp estado.hpp gestor.hpp grafo.hpp nodo.hpp
# Target "ruta": the executable called by sol-1.py. $@ is the target name.
# It does not install anything or need administrator permissions.
ruta: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@
