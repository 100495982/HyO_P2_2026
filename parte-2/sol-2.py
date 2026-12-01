#!/usr/bin/env python3
"""Part 2: route of minimum distance between two airports, with heuristic search.

Usage: ./sol-2.py input-file output-file

It runs the executable built by the Makefile in the directory of this script.
"""

import os
import subprocess
import sys

SCRIPT_DIRECTORY = os.path.dirname(os.path.realpath(__file__))
EXECUTABLE = os.path.join(SCRIPT_DIRECTORY, "ruta")
DATA_FILES = ("vertices.csv", "edges.csv")


def resolve(path):
    """A bare file name refers to the script's directory; other paths are kept."""
    if os.path.dirname(path):
        return path
    return os.path.join(SCRIPT_DIRECTORY, path)


def data_directory():
    """The current directory if it has the CSV files, else the script's one."""
    if all(os.path.isfile(name) for name in DATA_FILES):
        return os.getcwd()
    return SCRIPT_DIRECTORY


def main():
    if len(sys.argv) != 3:
        print("usage: sol-2.py input-file output-file", file=sys.stderr)
        return 2
    if not os.path.isfile(EXECUTABLE):
        print("error: executable not found; run 'make' first", file=sys.stderr)
        return 1

    input_file, output_file = (resolve(argument) for argument in sys.argv[1:])
    command = [EXECUTABLE, input_file, output_file, data_directory()]
    return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
