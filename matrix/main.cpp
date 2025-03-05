#include <iostream>
#include <random>
#include <future>
#include <tbb/parallel_for.h>

using namespace std;

int** create_matrix(int size)
{
    int** m = new int*[size];
    for (int i = 0; i < size; ++i)
    {
        m[i] = new int[size];
    }
    for (int i = 0; i < size; ++i){
      for (int j = 0; j < size; ++j){
        m[i][j] = 0;
      }
    }
    return m;
}

void destroy_matrix(int** m, int size)
{
    for (int i = 0; i < size; ++i)
    {
        delete[] m[i];
    }
    delete[] m;
}

template <class Generator>
int** initialize_matrix(int** m, int size, Generator& gen)
{
    for (int i = 0; i < size; ++i)
    {
        for (int j = 0; j < size; ++j)
        {
            m[i][j] = static_cast<int>(gen());
        }
    }
    return m;
}

void sequential_matrix_multiply(int** m1, int** m2, int** result, int size)
{
   for (int i = 0; i < size; i++)
   {
      for (int j = 0; j < size; j++)
      {
         int temp = 0;
         for (int k = 0; k < size; k++)
         {
            temp += m1[i][k] * m2[k][j];
         }
         result[i][j] = temp;
      }
   }
}

void parallel_matrix_multiply_ijk(int** m1, int** m2, int** result, int size)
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

void parallel_matrix_multiply_ikj(int** m1, int** m2, int** result, int size)
{
    tbb::parallel_for(0, size, [&](int i)
                      {
                          for (int k = 0; k < size; k++)
                          {
                              for (int j = 0; j < size; j++)
                              {
                                  result[i][j] += m1[i][k] * m2[k][j];
                              }
                          }
                      });

}

void parallel_matrix_multiply_jki(int** m1, int** m2, int** result, int size)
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

void parallel_matrix_multiply_jik(int** m1, int** m2, int** result, int size)
{
    tbb::parallel_for(0, size, [&](int i)
                      {
                          for (int k = 0; k < size; k++)
                          {
                              for (int j = 0; j < size; j++)
                              {
                                  result[i][j] += m1[i][k] * m2[k][j];
                              }
                          }
                      });

}

void parallel_matrix_multiply_kij(int** m1, int** m2, int** result, int size)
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

void parallel_matrix_multiply_kji(int** m1, int** m2, int** result, int size)
{
    tbb::parallel_for(0, size, [&](int i)
                      {
                          for (int k = 0; k < size; k++)
                          {
                              for (int j = 0; j < size; j++)
                              {
                                  result[i][j] += m1[i][k] * m2[k][j];
                              }
                          }
                      });

}

bool compare_matrices(int** m1, int** m2, int size) {
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) {
            if (m1[i][j] != m2[i][j]) {
                return false; // Matrices are different
            }
        }
    }
    return true; // Matrices are the same
}

int main() {
    constexpr int size[3] = {500, 1000, 2000};
    mt19937 gen(42);
    for (int run = 0; run < 10; run++) {
        cout << "Run number: " << run << endl;
        for (int row = 0; row < 3; row++) {
            cout << "Matrix size number: " << size[row] << endl;
            int** m1 = initialize_matrix(create_matrix(size[row]), size[row], gen);
            int** m2 = initialize_matrix(create_matrix(size[row]), size[row], gen);
            int** sequential_matrix = create_matrix(size[row]);
            int** parallel_matrix_ijk = create_matrix(size[row]);
            int** parallel_matrix_ikj = create_matrix(size[row]);
            int** parallel_matrix_jki = create_matrix(size[row]);
            int** parallel_matrix_jik = create_matrix(size[row]);
            int** parallel_matrix_kij = create_matrix(size[row]);
            int** parallel_matrix_kji = create_matrix(size[row]);

            auto time_call = [](auto&& f)
            {
                const auto start = chrono::high_resolution_clock::now();
                f();
                const auto end = chrono::high_resolution_clock::now();
                return chrono::duration_cast<chrono::milliseconds>(end - start).count();
            };

            std::cout << "Execution Time Sequential: " << time_call([&] {sequential_matrix_multiply(m1, m2, sequential_matrix, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel IJK: " << time_call([&] {parallel_matrix_multiply_ijk(m1, m2, parallel_matrix_ijk, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel IKJ: " << time_call([&] {parallel_matrix_multiply_ikj(m1, m2, parallel_matrix_ikj, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel JKI: " << time_call([&] {parallel_matrix_multiply_jki(m1, m2, parallel_matrix_jki, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel JIK: " << time_call([&] {parallel_matrix_multiply_jik(m1, m2, parallel_matrix_jik, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel KIJ: " << time_call([&] {parallel_matrix_multiply_kij(m1, m2, parallel_matrix_kij, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel KJI: " << time_call([&] {parallel_matrix_multiply_kji(m1, m2, parallel_matrix_kji, size[row]);}) << " milliseconds\n";

            if (compare_matrices(sequential_matrix, parallel_matrix_ijk, size[row])) {
                printf("Matrix sequential and Matrix parallel IJK are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel IJK are different!\n");
            }

            if (compare_matrices(sequential_matrix, parallel_matrix_ikj, size[row])) {
                printf("Matrix sequential and Matrix parallel IKJ are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel IKJ are different!\n");
            }

            if (compare_matrices(sequential_matrix, parallel_matrix_jki, size[row])) {
                printf("Matrix sequential and Matrix parallel JKI are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel JKI are different!\n");
            }

            if (compare_matrices(sequential_matrix, parallel_matrix_jik, size[row])) {
                printf("Matrix sequential and Matrix parallel JIK are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel JIK are different!\n");
            }

            if (compare_matrices(sequential_matrix, parallel_matrix_kij, size[row])) {
                printf("Matrix sequential and Matrix parallel KIJ are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel KIJ are different!\n");
            }

            if (compare_matrices(sequential_matrix, parallel_matrix_kji, size[row])) {
                printf("Matrix sequential and Matrix parallel KJI are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel KJI are different!\n");
            }

            destroy_matrix(m1, size[row]);
            destroy_matrix(m2, size[row]);
            destroy_matrix(sequential_matrix, size[row]);
            destroy_matrix(parallel_matrix_ijk, size[row]);
            destroy_matrix(parallel_matrix_ikj, size[row]);
            destroy_matrix(parallel_matrix_jki, size[row]);
            destroy_matrix(parallel_matrix_jik, size[row]);
            destroy_matrix(parallel_matrix_kij, size[row]);
            destroy_matrix(parallel_matrix_kji, size[row]);
        }
    }
    return 0;
}
