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
    m[i] = new float[size];
  }
  for (int i = 0; i < size; ++i){
    for (int j = 0; j < size; ++j){
      m[i][j] = 0;
    }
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

void sequencional_matrix_multiply_ikj(float** m1, float** m2, float** result, int size)
{
  for (int i = 0; i < size; i++)
  {
    for (int k = 0; k < size; k++)
    {
      for (int j = 0; j < size; j++)
      {
        result[i][j] += m1[i][k] * m2[k][j];
      }
    }
  }
}

void sequencional_matrix_multiply_jki(float** m1, float** m2, float** result, int size)
{
  for (int j = 0; j < size; j++)
  {
    for (int k = 0; k < size; k++)
    {
      for (int i = 0; i < size; i++)
      {
        result[i][j] += m1[i][k] * m2[k][j];
      }
    }
  }
}

void sequencional_matrix_multiply_jik(float** m1, float** m2, float** result, int size)
{
  for (int j = 0; j < size; j++)
  {
    for (int i = 0; i < size; i++)
    {
      for (int k = 0; k < size; k++)
      {
        result[i][j] += m1[i][k] * m2[k][j];
      }
    }
  }
}

void sequencional_matrix_multiply_kij(float** m1, float** m2, float** result, int size)
{
  for (int k = 0; k < size; k++)
  {
    for (int i = 0; i < size; i++)
    {
      for (int j = 0; j < size; j++)
      {
        result[i][j] += m1[i][k] * m2[k][j];
      }
    }
  }
}

void sequencional_matrix_multiply_kji(float** m1, float** m2, float** result, int size)
{
  for (int k = 0; k < size; k++)
  {
    for (int j = 0; j < size; j++)
    {
      for (int i = 0; i < size; i++)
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

void parallel_matrix_multiply_ikj(float** m1, float** m2, float** result, int size)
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

void parallel_matrix_multiply_jki(float** m1, float** m2, float** result, int size)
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

void parallel_matrix_multiply_jik(float** m1, float** m2, float** result, int size)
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

void parallel_matrix_multiply_kij(float** m1, float** m2, float** result, int size)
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

void parallel_matrix_multiply_kji(float** m1, float** m2, float** result, int size)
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
  int thread_counts[] = {2, 4, 8};
  int runs = 10;
  constexpr int size[3] = {500, 1000, 2000};
  mt19937 gen(42);
  for (int threads : thread_counts) {
    int sequencional_ijk_sum[3] = {0, 0, 0};
    int sequencional_ikj_sum[3] = {0, 0, 0};
    int sequencional_jki_sum[3] = {0, 0, 0};
    int sequencional_jik_sum[3] = {0, 0, 0};
    int sequencional_kij_sum[3] = {0, 0, 0};
    int sequencional_kji_sum[3] = {0, 0, 0};

    int parallel_ijk_sum[3] = {0, 0, 0};
    int parallel_ikj_sum[3] = {0, 0, 0};
    int parallel_jki_sum[3] = {0, 0, 0};
    int parallel_jik_sum[3] = {0, 0, 0};
    int parallel_kij_sum[3] = {0, 0, 0};
    int parallel_kji_sum[3] = {0, 0, 0};
    std::cout << "Running with " << threads << " threads\n";

    tbb::global_control global_limit(tbb::global_control::max_allowed_parallelism, threads);

    for (int run = 0; run < runs; run++) {
      cout << "Run number: " << run << endl;
      for (int row = 0; row < 3; row++) {
        cout << "Matrix size number: " << size[row] << endl;
        float** m1 = initialize_matrix(create_matrix(size[row]), size[row], gen);
        float** m2 = initialize_matrix(create_matrix(size[row]), size[row], gen);
        float** sequencional_matrix_ijk = create_matrix(size[row]);
        float** sequencional_matrix_ikj = create_matrix(size[row]);
        float** sequencional_matrix_jki = create_matrix(size[row]);
        float** sequencional_matrix_jik = create_matrix(size[row]);
        float** sequencional_matrix_kij = create_matrix(size[row]);
        float** sequencional_matrix_kji = create_matrix(size[row]);
        float** parallel_matrix_ijk = create_matrix(size[row]);
        float** parallel_matrix_ikj = create_matrix(size[row]);
        float** parallel_matrix_jki = create_matrix(size[row]);
        float** parallel_matrix_jik = create_matrix(size[row]);
        float** parallel_matrix_kij = create_matrix(size[row]);
        float** parallel_matrix_kji = create_matrix(size[row]);

        auto time_call = [](auto&& f)
        {
          const auto start = chrono::high_resolution_clock::now();
          f();
          const auto end = chrono::high_resolution_clock::now();
          return chrono::duration_cast<chrono::milliseconds>(end - start).count();
        };

        int sequencional_ijk = time_call([&] {sequencional_matrix_multiply_ijk(m1, m2, sequencional_matrix_ijk, size[row]);});
        int sequencional_ikj = time_call([&] {sequencional_matrix_multiply_ikj(m1, m2, sequencional_matrix_ikj, size[row]);});
        int sequencional_jki = time_call([&] {sequencional_matrix_multiply_jki(m1, m2, sequencional_matrix_jki, size[row]);});
        int sequencional_jik = time_call([&] {sequencional_matrix_multiply_jik(m1, m2, sequencional_matrix_jik, size[row]);});
        int sequencional_kij = time_call([&] {sequencional_matrix_multiply_kij(m1, m2, sequencional_matrix_kij, size[row]);});
        int sequencional_kji = time_call([&] {sequencional_matrix_multiply_kji(m1, m2, sequencional_matrix_kji, size[row]);});

        int parallel_ijk = time_call([&] {parallel_matrix_multiply_ijk(m1, m2, parallel_matrix_ijk, size[row]);});
        int parallel_ikj = time_call([&] {parallel_matrix_multiply_ikj(m1, m2, parallel_matrix_ikj, size[row]);});
        int parallel_jki = time_call([&] {parallel_matrix_multiply_jki(m1, m2, parallel_matrix_jki, size[row]);});
        int parallel_jik = time_call([&] {parallel_matrix_multiply_jik(m1, m2, parallel_matrix_jik, size[row]);});
        int parallel_kij = time_call([&] {parallel_matrix_multiply_kij(m1, m2, parallel_matrix_kij, size[row]);});
        int parallel_kji = time_call([&] {parallel_matrix_multiply_kji(m1, m2, parallel_matrix_kji, size[row]);});

        sequencional_ijk_sum[row] += sequencional_ijk;
        sequencional_ikj_sum[row] += sequencional_ikj;
        sequencional_jki_sum[row] += sequencional_jki;
        sequencional_jik_sum[row] += sequencional_jik;
        sequencional_kij_sum[row] += sequencional_kij;
        sequencional_kji_sum[row] += sequencional_kji;

        parallel_ijk_sum[row] += parallel_ijk;
        parallel_ikj_sum[row] += parallel_ikj;
        parallel_jki_sum[row] += parallel_jki;
        parallel_jik_sum[row] += parallel_jik;
        parallel_kij_sum[row] += parallel_kij;
        parallel_kji_sum[row] += parallel_kji;

        std::cout << "Execution Time Sequencional IJK: " << sequencional_ijk << " milliseconds\n";

        std::cout << "Execution Time Sequencional IKJ: " << sequencional_ikj << " milliseconds\n";

        std::cout << "Execution Time Sequencional JKI: " << sequencional_jki << " milliseconds\n";

        std::cout << "Execution Time Sequencional JIK: " << sequencional_jik << " milliseconds\n";

        std::cout << "Execution Time Sequencional KIJ: " << sequencional_kij << " milliseconds\n";

        std::cout << "Execution Time Sequencional KJI: " << sequencional_kji << " milliseconds\n";

        std::cout << "Execution Time Parallel IJK: " << parallel_ijk << " milliseconds\n";

        std::cout << "Execution Time Parallel IKJ: " << parallel_ikj << " milliseconds\n";

        std::cout << "Execution Time Parallel JKI: " << parallel_jki << " milliseconds\n";

        std::cout << "Execution Time Parallel JIK: " << parallel_jik << " milliseconds\n";

        std::cout << "Execution Time Parallel KIJ: " << parallel_kij << " milliseconds\n";

        std::cout << "Execution Time Parallel KJI: " << parallel_kji << " milliseconds\n";

        if (compare_matrices(sequencional_matrix_ijk, parallel_matrix_ijk, size[row])) {
          printf("Matrix sequencional and Matrix parallel IJK are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel IJK are different!\n");
        }

        if (compare_matrices(sequencional_matrix_ikj, parallel_matrix_ikj, size[row])) {
          printf("Matrix sequencional and Matrix parallel IJK are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel IJK are different!\n");
        }

        if (compare_matrices(sequencional_matrix_jki, parallel_matrix_jki, size[row])) {
          printf("Matrix sequencional and Matrix parallel JKI are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel JKI are different!\n");
        }

        if (compare_matrices(sequencional_matrix_jik, parallel_matrix_jik, size[row])) {
          printf("Matrix sequencional and Matrix parallel JIK are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel JIK are different!\n");
        }

        if (compare_matrices(sequencional_matrix_kij, parallel_matrix_kij, size[row])) {
          printf("Matrix sequencional and Matrix parallel KIJ are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel KIJ are different!\n");
        }

        if (compare_matrices(sequencional_matrix_kji, parallel_matrix_kji, size[row])) {
          printf("Matrix sequencional and Matrix parallel KJI are the same!\n");
        } else {
          printf("Matrix sequencional and Matrix parallel KJI are different!\n");
        }

        destroy_matrix(m1, size[row]);
        destroy_matrix(m2, size[row]);
        destroy_matrix(sequencional_matrix_ijk, size[row]);
        destroy_matrix(sequencional_matrix_ikj, size[row]);
        destroy_matrix(sequencional_matrix_jki, size[row]);
        destroy_matrix(sequencional_matrix_jik, size[row]);
        destroy_matrix(sequencional_matrix_kij, size[row]);
        destroy_matrix(sequencional_matrix_kji, size[row]);
        destroy_matrix(parallel_matrix_ijk, size[row]);
        destroy_matrix(parallel_matrix_ikj, size[row]);
        destroy_matrix(parallel_matrix_jki, size[row]);
        destroy_matrix(parallel_matrix_jik, size[row]);
        destroy_matrix(parallel_matrix_kij, size[row]);
        destroy_matrix(parallel_matrix_kji, size[row]);
      }
    }

    for (int row = 0; row < 3; row++) {
      std::cout << "For size : " << size[row] << " X " << size[row] << "\n";

      std::cout << "Average execution Time Sequencional IJK: " << sequencional_ijk_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Sequencional IKJ: " << sequencional_ikj_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Sequencional JKI: " << sequencional_jki_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Sequencional JIK: " << sequencional_jik_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Sequencional KIJ: " << sequencional_kij_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Sequencional KJI: " << sequencional_kji_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel IJK: " << parallel_ijk_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel IKJ: " << parallel_ikj_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel JKI: " << parallel_jki_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel JIK: " << parallel_jik_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel KIJ: " << parallel_kij_sum[row]/runs << " milliseconds\n";

      std::cout << "Average execution Time Parallel KJI: " << parallel_kji_sum[row]/runs << " milliseconds\n";
    }
  }
  return 0;
}
