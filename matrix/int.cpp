#include <iostream>
#include <random>
#include <future>
#include <tbb/parallel_for.h>
#include <tbb/global_control.h>

using namespace std;

float** create_matrix(int size)
{
  float** m = new float*[size];
  for (int i = 0; i < size; ++i)
  {
    m[i] = new float[size]();
  }
  return m;
}

void destroy_matrix(float** m, int size)
{
    for (int i = 0; i < size; ++i)
    {
        delete[] m[i];
    }
    delete[] m;
}

template <class Generator>
float** initialize_matrix(float** m, int size, Generator& gen)
{
  uniform_real_distribution<float> distribution(0.0, 10.0);
  for (int i = 0; i < size; ++i)
  {
    for (int j = 0; j < size; ++j)
    {
      m[i][j] = distribution(gen);
    }
  }
  return m;
}

void sequencional_matrix_multiply_ijk(float** m1, float** m2, float** result, int size)
{
  for (int i = 0; i < size; i++)
  {
    for (int j = 0; j < size; j++)
    {
      for (int k = 0; k < size; k++)
      {
        result[i][j] += m1[i][k] * m2[k][j];
      }
    }
  }
}

void parallel_matrix_multiply_ijk(float** m1, float** m2, float** result, int size)
{
  tbb::parallel_for(0, size, [&](int i)
                    {
                      for (int j = 0; j < size; j++)
                      {
                        for (int k = 0; k < size; k++)
                        {
                          result[i][j] += m1[i][k] * m2[k][j];
                        }
                      }
                    });
}

bool compare_matrices(float** m1, float** m2, int size, float tolerance = 1e-5)
{
  for (int i = 0; i < size; ++i) {
    for (int j = 0; j < size; ++j) {
      if (abs(m1[i][j] - m2[i][j]) > tolerance) {
        return false;
      }
    }
  }
  return true;
}

int main() {
  constexpr int size = 500;
  mt19937 gen(42);

  float** m1 = initialize_matrix(create_matrix(size), size, gen);
  float** m2 = initialize_matrix(create_matrix(size), size, gen);
  float** seq_result = create_matrix(size);
  float** par_result = create_matrix(size);

  auto time_call = [](auto&& f)
  {
    const auto start = chrono::high_resolution_clock::now();
    f();
    const auto end = chrono::high_resolution_clock::now();
    return chrono::duration_cast<chrono::milliseconds>(end - start).count();
  };

  int seq_time = time_call([&] { sequencional_matrix_multiply_ijk(m1, m2, seq_result, size); });
  int par_time = time_call([&] { parallel_matrix_multiply_ijk(m1, m2, par_result, size); });

  cout << "Sequential Execution Time: " << seq_time << " ms\n";
  cout << "Parallel Execution Time: " << par_time << " ms\n";

  if (compare_matrices(seq_result, par_result, size)) {
    cout << "Matrices are identical within tolerance.\n";
  } else {
    cout << "Matrices differ!\n";
  }

  destroy_matrix(m1, size);
  destroy_matrix(m2, size);
  destroy_matrix(seq_result, size);
  destroy_matrix(par_result, size);

  return 0;
}
