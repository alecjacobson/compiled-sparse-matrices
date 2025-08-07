#!/bin/bash

LIBIGL_INCLUDE_DIR="/Users/ajx/Repos/libigl/include/"
EIGEN_INCLUDE_DIR="$LIBIGL_INCLUDE_DIR/../external/eigen"
CC="clang++"
CC="/usr/local/Cellar/gcc/11.2.0/bin/g++-11"
$CC -O3 -ffast-math -march=native -DNDEBUG -std=c++14 -o sparseprod main.cpp \
  -I$LIBIGL_INCLUDE_DIR \
  -I$EIGEN_INCLUDE_DIR \
  -DLIBIGL_INCLUDE_DIR="\"$LIBIGL_INCLUDE_DIR\"" \
  -DEIGEN_INCLUDE_DIR="\"$EIGEN_INCLUDE_DIR\"" \
  -DCC="\"$CC\"" \
  && \
./sparseprod "$@"
