#include <iostream>
#include <fstream>
#include <vector>
#include <thread>
#include <mutex>
#include <string>
#include <stdexcept>
#include <locale>
#include <windows.h>

using namespace std;


vector<vector<int>> readMatrix(const string& filename, int& rows, int& cols) {
    ifstream fin(filename);
    if (!fin) throw runtime_error("Не вдалось відкрити файл матриці: " + filename);

    if (!(fin >> rows >> cols) || rows <= 0 || cols <= 0)
        throw runtime_error("Некоректний заголовок матриці (rows cols)");

    vector<vector<int>> A(rows, vector<int>(cols));
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (!(fin >> A[i][j])) {
                throw runtime_error("Недостатньо даних для матриці на позиції (" + to_string(i) + "," + to_string(j) + ")");
            }
        }
    }
    return A;
}

vector<int> readVector(const string& filename, int& size) {
    ifstream fin(filename);
    if (!fin) throw runtime_error("Не вдалось відкрити файл вектора: " + filename);

    if (!(fin >> size) || size <= 0)
        throw runtime_error("Некоректний заголовок вектора (size)");

    vector<int> b(size);
    for (int i = 0; i < size; i++) {
        if (!(fin >> b[i])) {
            throw runtime_error("Недостатньо даних для вектора на позиції " + to_string(i));
        }
    }
    return b;
}


void multiplyRowsRange(const vector<vector<int>>& A, const vector<int>& b,
    vector<int>& c, int startRow, int endRow) {
    const int cols = static_cast<int>(b.size());
    for (int i = startRow; i < endRow; i++) {
        long long sum = 0;
        for (int j = 0; j < cols; j++) {
            sum += static_cast<long long>(A[i][j]) * b[j];
        }
        c[i] = static_cast<int>(sum);
    }
}


void Task1(const string& matrixFile, const string& vectorFile, int numThreads) {
    int rows = 0, cols = 0, size = 0;
    auto A = readMatrix(matrixFile, rows, cols);
    auto b = readVector(vectorFile, size);

    if (cols != size) {
        throw runtime_error("Помилка: кількість стовпців матриці ≠ довжині вектора");
    }
    if (numThreads <= 0) {
        throw runtime_error("Кількість потоків має бути > 0");
    }
    if (rows < numThreads) {
   
        numThreads = rows;
    }

    vector<int> c(rows, 0);
    vector<thread> threads;
    threads.reserve(numThreads);


    int base = rows / numThreads;
    int rem = rows % numThreads;
    int start = 0;

    for (int t = 0; t < numThreads; t++) {
        int take = base + (t < rem ? 1 : 0);
        int end = start + take;
        threads.emplace_back(multiplyRowsRange, cref(A), cref(b), ref(c), start, end);
        start = end;
    }

    for (auto& th : threads) th.join();

    cout << "Результат (Task1, рядки): ";
    for (int x : c) cout << x << " ";
    cout << "\n";
}


mutex mtx;

void multiplyColsRangeAccumulate(const vector<vector<int>>& A, const vector<int>& b,
    vector<int>& c, int startCol, int endCol) {
    const int rows = static_cast<int>(A.size());
    for (int i = 0; i < rows; i++) {
        long long partial = 0;
        for (int j = startCol; j < endCol; j++) {
            partial += static_cast<long long>(A[i][j]) * b[j];
        }

        lock_guard<mutex> lock(mtx);
        c[i] += static_cast<int>(partial);
    }
}

void Task2(const string& matrixFile, const string& vectorFile, int numThreads) {
    int rows = 0, cols = 0, size = 0;
    auto A = readMatrix(matrixFile, rows, cols);
    auto b = readVector(vectorFile, size);

    if (cols != size) {
        throw runtime_error("Помилка: кількість стовпців матриці ≠ довжині вектора");
    }
    if (numThreads <= 0) {
        throw runtime_error("Кількість потоків має бути > 0");
    }
    if (cols < numThreads) {
        numThreads = cols;
    }

    vector<int> c(rows, 0);
    vector<thread> threads;
    threads.reserve(numThreads);


    int base = cols / numThreads;
    int rem = cols % numThreads;
    int start = 0;

    for (int t = 0; t < numThreads; t++) {
        int take = base + (t < rem ? 1 : 0);
        int end = start + take;
        threads.emplace_back(multiplyColsRangeAccumulate, cref(A), cref(b), ref(c), start, end);
        start = end;
    }

    for (auto& th : threads) th.join();

    cout << "Результат (Task2, стовпці): ";
    for (int x : c) cout << x << " ";
    cout << "\n";
}


int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    setlocale(LC_ALL, "ukr");
    try {
      
        Task1("C:/Users/nicks/Desktop/matrix.txt",
            "C:/Users/nicks/Desktop/vector.txt",
            2);

        Task2("C:/Users/nicks/Desktop/matrix.txt",
            "C:/Users/nicks/Desktop/vector.txt",
            2);
    }
    catch (const exception& ex) {
        cerr << "Помилка виконання: " << ex.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
