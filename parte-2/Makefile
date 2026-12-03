# Builds the executable of part 2 in this directory.
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -pedantic

SOURCES = main.cpp grafo.cpp
HEADERS = abierta.hpp busqueda.hpp cerrada.hpp estado.hpp gestor.hpp grafo.hpp nodo.hpp

ruta: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@
