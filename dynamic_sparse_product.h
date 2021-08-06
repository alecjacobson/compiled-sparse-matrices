#include <Eigen/Core>
#include <Eigen/Sparse>

Eigen::VectorXd dynamic_sparse_product(
  const Eigen::SparseMatrix<double> & S,
  const Eigen::VectorXd & x);
