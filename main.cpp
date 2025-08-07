#include <igl/matlab_format.h>
#include <igl/STR.h>
#include <igl/cotmatrix.h>
#include <igl/read_triangle_mesh.h>
#include <igl/get_seconds.h>
#include <Eigen/Core>
#include <Eigen/Sparse>
#include <iostream>
#include <fstream>
#include "dynamic_sparse_product.h"
#include <dlfcn.h>
#include <cstdlib>

// https://stackoverflow.com/a/478960/148668
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <array>
std::string exec(const char* cmd) {
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}



void sparse_product_gen(
  const Eigen::SparseMatrix<double> & S,
  const Eigen::VectorXd & x,
  std::ostream & os)
{
  os<<R"( 
#include "dynamic_sparse_product.h"

Eigen::VectorXd dynamic_sparse_product(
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
  os<<"  return y;\n";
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

int main(int argc, char * argv[])
{
  std::cout<<"CC: "<<CC<<std::endl;
  const auto & tictoc = []()
  {
    static double t_start = igl::get_seconds();
    double diff = igl::get_seconds()-t_start;
    t_start += diff;
    return diff;
  };

  Eigen::SparseMatrix<double> S;
  Eigen::MatrixXd V;
  Eigen::MatrixXi F;
  {
    igl::read_triangle_mesh(argv[1],V,F);
    igl::cotmatrix(V,F,S);
  }
  Eigen::VectorXd x = Eigen::VectorXd::LinSpaced(S.cols(),0,S.cols()-1);
  const int R = 10000;
  Eigen::VectorXd ye,ya,yd;
  for(int p = 0;p<2;p++)
  {
    if(p==1) tictoc();
    for(int r = 0;r<R;r++)
    {
      ye = S*x;
    }
  }
  printf("  Eigen: %g\n",tictoc());

  for(int p = 0;p<2;p++)
  {
    if(p==1) tictoc();
    for(int r = 0;r<R;r++)
    {
      ya = sparse_product(S,x);
    }
  }
  printf("  naïve: %g\n",tictoc());

  tictoc();
  const std::string base = "dynamic_sparse_product";
  const std::string cpp = base+".cpp";
  const std::string dylib = base+".dylib";
  {
    std::ofstream os(cpp);
    sparse_product_gen(S,x,os);
  }
  printf("    gen: %g\n",tictoc());
  {
    std::string compiler = STR(CC<<" -O3 -DNDEBUG -std=c++14 -march=native -ffast-math ");
    std::string output = STR("-dynamiclib -flat_namespace -o "+dylib+" ");
    std::string includes = STR("-I"<<EIGEN_INCLUDE_DIR<<" ");
    std::string cmd = compiler+includes+output+cpp;
    std::system(cmd.c_str());
  }
  printf("compile: %g\n",tictoc());
  // could figure out a procedural way of getting the mangled name:
  // https://stackoverflow.com/a/12406668/148668
  std::string mangled = exec("nm dynamic_sparse_product.dylib | sed -ne \"s/^[0-9a-f]* T _\\(.*\\)/\\1/p\"");
  mangled.erase(mangled.size() - 1);
  printf("   find: %g\n",tictoc());
  const auto print_error = []()
  {
    char *errstr;
    errstr = dlerror();
    if (errstr != NULL)
    {
      printf ("A dynamic linking error occurred: (%s)\n", errstr);
      exit(1);
    }
  };
  // https://stackoverflow.com/questions/496664/c-dynamic-shared-library-on-linux
  typedef Eigen::VectorXd (*dynamic_sparse_product_func_ptr)(
    const Eigen::SparseMatrix<double> &, 
    const Eigen::VectorXd&);
  void* handle = dlopen(dylib.c_str(), RTLD_LAZY);
  print_error();
  auto dynamic_sparse_product = 
    (dynamic_sparse_product_func_ptr) dlsym(handle, mangled.c_str()); 
  print_error();
  printf("   link: %g\n",tictoc());
  for(int p = 0;p<2;p++)
  {
    if(p==1) tictoc();
    for(int r = 0;r<R;r++)
    {
      yd = dynamic_sparse_product(S,x);
    }
  }
  printf("dynamic: %g\n",tictoc());
  printf("‖ye-ya‖: %g\n",(ya-ye).array().abs().maxCoeff());
  printf("‖ye-yd‖: %g\n",(yd-ye).array().abs().maxCoeff());
}
