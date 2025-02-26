#include <iostream>
#include <random>
#include <vector>
#include <future>
#include <thread>

using namespace std;

int** create_matrix(int size)
{
    int** m = new int*[size];
    for (int i = 0; i < size; ++i)
    {
        m[i] = new int[size];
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

void parallel_matrix_multiply(int** m1, int** m2, int** result, int size)
{
    vector<thread> threads;

    for (int i = 0; i < size; i++)
    {
        threads.emplace_back([=]()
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
        });
    }

    for (auto& t : threads)
    {
        t.join();
    }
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
            int** parallel_matrix = create_matrix(size[row]);

            auto time_call = [](auto&& f)
            {
                const auto start = chrono::high_resolution_clock::now();
                f();
                const auto end = chrono::high_resolution_clock::now();
                return chrono::duration_cast<chrono::milliseconds>(end - start).count();
            };

            std::cout << "Execution Time Sequential: " << time_call([&] {sequential_matrix_multiply(m1, m2, sequential_matrix, size[row]);}) << " milliseconds\n";

            std::cout << "Execution Time Parallel: " << time_call([&] {parallel_matrix_multiply(m1, m2, parallel_matrix, size[row]);}) << " milliseconds\n";

            if (compare_matrices(sequential_matrix, parallel_matrix, size[row])) {
                printf("Matrix sequential and Matrix parallel are the same!\n");
            } else {
                printf("Matrix sequential and Matrix parallel are different!\n");
            }

            destroy_matrix(m1, size[row]);
            destroy_matrix(m2, size[row]);
            destroy_matrix(sequential_matrix, size[row]);
            destroy_matrix(parallel_matrix, size[row]);
        }
    }
    return 0;
}
