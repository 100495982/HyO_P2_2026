// main.cpp - Entry point of part 3. It is normally invoked through sol-3.py.
//
// Usage: ./ruta input-file output-file [data-directory]
#include <exception>
#include <iostream>

#include "gestor.hpp"

int main(int argc, char** argv) {
    // Expect input and output files, plus an optional folder with the CSVs.
    if (argc != 3 && argc != 4) {
        std::cerr << "usage: " << argv[0] << " input-file output-file [data-directory]\n";
        return 2;
    }
    try {
        // Without a data directory, the CSVs are looked for in the current one.
        Manager manager(argv[1], argv[2], argc == 4 ? argv[3] : ".");
        manager.run();
    // Any error (bad file, unknown airport...) is reported and exits with code 1.
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
