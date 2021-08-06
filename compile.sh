#!/bin/bash

LIBIGL_INCLUDE_DIR="/Users/ajx/Repos/libigl/include/"
EIGEN_INCLUDE_DIR="$LIBIGL_INCLUDE_DIR/../external/eigen"
clang++ -O3 -ffast-math -march=native -DNDEBUG -std=c++14 -o sparseprod main.cpp \
  -I$LIBIGL_INCLUDE_DIR \
  -I$EIGEN_INCLUDE_DIR \
  -DLIBIGL_INCLUDE_DIR="\"$LIBIGL_INCLUDE_DIR\"" \
  -DEIGEN_INCLUDE_DIR="\"$EIGEN_INCLUDE_DIR\"" \
  && \
./sparseprod "$@"
