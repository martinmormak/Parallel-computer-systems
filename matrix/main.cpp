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
    for (size_t i = 0; i < size; ++i)
    {
        for (size_t j = 0; j < size; ++j)
        {
            m[i][j] = static_cast<int>(gen());
        }
    }
    return m;
}

void sequential_matrix_multiply(int** m1, int** m2, int** result, size_t size)
{
   for (size_t i = 0; i < size; i++)
   {
      for (size_t j = 0; j < size; j++)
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
    vector<future<void>> futures;

    for (int i = 0; i < size; i++)
    {
        futures.push_back(async(launch::async, [=]()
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
        }));
    }

    for (auto& f : futures)
    {
        f.get();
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
    constexpr int maxVal[3] = {500, 1000, 2000};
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
                auto start = chrono::high_resolution_clock::now();
                f();
                auto end = chrono::high_resolution_clock::now();
                return chrono::duration_cast<chrono::milliseconds>(end - start).count();
            };

            printf("Execution Time Sequential: %lld milliseconds\n", time_call([&] {sequential_matrix_multiply(m1, m2, sequential_matrix, size[row]);}));

            printf("Execution Time Parallel: %lld milliseconds\n", time_call([&] {parallel_matrix_multiply(m1, m2, parallel_matrix, size[row]);}));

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
