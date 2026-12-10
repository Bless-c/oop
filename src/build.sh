#!/bin/sh
find . -type f -name "*.cpp" -exec g++ -std=c++20 {} +
