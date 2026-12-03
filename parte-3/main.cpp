// main.cpp - Entry point of part 3. It is normally invoked through sol-3.py.
//
// Usage: ./ruta input-file output-file [data-directory]
#include <exception>
#include <iostream>

#include "gestor.hpp"

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        std::cerr << "usage: " << argv[0] << " input-file output-file [data-directory]\n";
        return 2;
    }
    try {
        Manager manager(argv[1], argv[2], argc == 4 ? argv[3] : ".");
        manager.run();
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
