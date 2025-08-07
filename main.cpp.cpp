//#!/bin/bash
/*/../bin/ls > /dev/null
# BEGIN BASH SCRIPT
export PS4=""
set -o xtrace
source ~/.profile
echo $DYLD_FALLBACK_LIBRARY_PATH
TEMP="$0.cpp"
printf "//" | cat - $0 >$TEMP
#/usr/local/opt/llvm/bin/clang++ -fopenmp=libiomp5 -I /usr/local/include/libiomp/ -liomp5 -g -O0 -std=c++11 -ferror-limit=4 -o .main $TEMP -msse4.2 \
#g++-4.8   -g -O0 -std=c++11 -fopenmp -o .main $TEMP -msse4.2 -m32 \
#clang++ -g -O3 -std=c++11 -o .main $TEMP -DNDEBUG -msse4.2 \
LIBIGL="/Users/ajx/Repos/libigl/"
#-DIGL_STATIC_LIBRARY \
#  -L$LIBIGL/build -ligl -ligl_comiso -ligl_embree -ligl_opengl -ligl_opengl_glfw -ligl_opengl_glfw_imgui -ligl_png -ligl_predicates -ligl_stb_image -ligl_tetgen -ligl_triangle -ligl_xml -limgui \
#clang++ -g -O0 -std=c++14 -o .main $TEMP -msse4.2 \
clang++ -g -O3 -ffast-math -march=native -DNDEBUG -std=c++14 -o .main $TEMP -msse4.2 \
  -I. \
  -I$LIBIGL/include \
  -I$LIBIGL/external/Eigen \
  -I$LIBIGL/external/glad/include \
  -I$LIBIGL/external/glfw/include \
  -I$LIBIGL/external/AntTweakBar/include \
  -I$LIBIGL/external/AntTweakBar/src \
  -I$LIBIGL/external/tetgen \
  -I$LIBIGL/external/tinyxml2/ \
  -I$LIBIGL/external/Singular_Value_Decomposition/ \
  -I/usr/local/include/ -I/usr/include/ \
  -framework Carbon -framework QuartzCore -framework IOKit \
  -I$LIBIGL/external/nanogui/include \
  -I$LIBIGL/external/nanogui/ext \
  -I$LIBIGL/external/nanogui/ext/nanovg/src \
  -I$LIBIGL/external/embree/ \
  -I$LIBIGL/external/triangle/ \
  -I$LIBIGL/external/embree/include \
  -I/Applications/MATLAB_R2020b.app/extern/include/ \
  -L$LIBIGL/build -lCoMISo -lglad -lglfw3 -limguizmo -lpredicates -ltetgen -ltinyxml2 -ltriangle \
  -L/Applications/MATLAB_R2020b.app/bin/maci64/ -lmx -lmat -lmex -leng \
  -I/usr/local/mosek/7/tools/platform/osx64x86/h \
  -framework OpenGL \
  -framework AppKit \
  -I/Users/ajx/Dropbox/ \
  && install_name_tool -change "@rpath/libgmp.3.dylib" /Applications/MATLAB_R2020b.app/bin/maci64/libgmp.3.dylib .main \
  && install_name_tool -change "@rpath/libmat.dylib" /Applications/MATLAB_R2020b.app/bin/maci64/libmat.dylib .main \
  && install_name_tool -change "@rpath/libmx.dylib" /Applications/MATLAB_R2020b.app/bin/maci64/libmx.dylib .main \
  && ./.main "$@"
#&& /Applications/Xcode.app/Contents/Developer/usr/bin/lldb -b -o r ./.main -- "$@"
#-DIGL_STATIC_LIBRARY -L$LIBIGL/build -ligl -ligl_opengl -ligl_opengl_glfw \
#-L$LIBIGL/lib/ -lstb_image \
#-L$LIBIGL/lib/ -lembree -lembree_avx -lembree_sse42 -lembree_avx2 -lsys -llexers -lsimd \
#-L/usr/local/mosek/7/tools/platform/osx64x86/bin -lmosek64 \
#-L$LIBIGL/lib -ltinyxml2 \
#-L/usr/local/lib -lboost_thread-mt -lboost_system-mt \
#-L$LIBIGL/external/AntTweakBar/lib -lAntTweakBar \
#-L/usr/local/lib -lboost_program_options-mt -fno-math-errno \
#-L$LIBIGL/lib -lglfw3 \
#-I~/Documents/eigen/ \
#-framework GLUT \
#-I$LIBIGL/external/glfw/include \
#  -L$LIBIGL/external/glfw/lib -lglfw3 -framework Carbon -framework QuartzCore -framework IOKit \
#  -I$LIBIGL/external/nanogui/include \
#  -I$LIBIGL/external/nanogui/ext \
#  -I$LIBIGL/external/nanogui/ext/nanovg/src \
#  -L$LIBIGL/external/nanogui/build -lnanogui \
#  -L$LIBIGL/external/nanogui/ext/nanovg \
#rm -f .main
#rm -f $TEMP
# END BASH SCRIPT
exit
*/

#include <igl/matlab_format.h>
#include <Eigen/Core>
#include <Eigen/Sparse>
#include <iostream>

void sparse_product_gen(
  const Eigen::SparseMatrix<double> & S,
  const Eigen::VectorXd & x,
  std::ostream & os)
{
  os<<R"( 
#include <Eigen/Core>
#include <Eigen/Sparse>

Eigen::VectorXd sparse_product(
  const Eigen::SparseMatrix<double> & S,
  const Eigen::VectorXd & x)
{)";
  // still using dynamic size...
  os<<"  Eigen::VectorXd y = Eigen::VectorXd::Zero("<<S.rows()<<");\n";
  os<<"  double * res = y.data();\n";
  os<<"  const double * lhs = S.valuePtr();\n";
  os<<"  const double * rhs = x.data();\n";
  Eigen::Index n = S.outerSize();
  Eigen::Index z = 0;
  for(Eigen::Index i=0;i<n;i++)
  {
    // process ith row
    for(Eigen::SparseMatrix<double>::InnerIterator it(S,i); it ;++it)
    {
      //y.coeffRef(it.index(),c) += it.value() * x.coeff(i,c);
      os<<"  res["<<it.index()<<"] += lhs["<<z++<<"] * rhs["<<i<<"];\n";
    }
  }
  
  os<<"}\n";
}

Eigen::VectorXd sparse_product(
  const Eigen::SparseMatrix<double> & S,
  const Eigen::VectorXd & x)
{
  Eigen::VectorXd y = Eigen::VectorXd::Zero(S.rows());
  // Number of columns in S / rows in x
  Eigen::Index n = S.outerSize();
  for(Eigen::Index c=0;c<x.cols();c++)
  {
    for(Eigen::Index i=0;i<n;i++)
    {
      // process ith row
      for(Eigen::SparseMatrix<double>::InnerIterator it(S,i); it ;++it)
      {
        y.coeffRef(it.index(),c) += it.value() * x.coeff(i,c);
      }
    }
  }
  return y;
}

int main()
{
  Eigen::MatrixXd D = (Eigen::MatrixXd(2,3)<<8,0,6,3,5,0).finished();
  Eigen::SparseMatrix<double> S = D.sparseView();
  Eigen::VectorXd x = Eigen::VectorXd::LinSpaced(S.cols(),0,S.cols()-1);
  {
    Eigen::VectorXd y = S*x;
    std::cout<<igl::matlab_format(y,"y")<<std::endl;
  }
  {
    Eigen::VectorXd y = sparse_product(S,x);
    std::cout<<igl::matlab_format(y,"y")<<std::endl;
  }
  {
    sparse_product_gen(S,x,std::cout);
  }
}
