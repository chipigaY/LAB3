#include <iostream>
#include <Windows.h>
#include <ctime>
#include <cstdlib>
#include <cmath>
using namespace std;

int* segment1 = nullptr;
int* segment2 = nullptr;
int size1 = 0, size2 = 0;
static int* table[100];
static int ptrCount = 0;

int* NewPointer(void* p, int bytes) {
    if (ptrCount >= 100) {
        cout << "Ошибка: превышено максимальное количество указателей!" << endl;
        return nullptr;
    }

    int elements = (bytes + sizeof(int) - 1) / sizeof(int);
    int selectedSegment = 0;
    if (size2 < size1) {
        selectedSegment = 1;
    }

    int* newPtr = nullptr;
    if (selectedSegment == 0) {
        int* newSegment = new int[size1 + elements];
        for (int i = 0; i < size1; i++) {
            *(newSegment + i) = *(segment1 + i);
        }
        newPtr = newSegment + size1;
        delete[] segment1;
        segment1 = newSegment;
        size1 += elements;
    }
    else {
        int* newSegment = new int[size2 + elements];
        for (int i = 0; i < size2; i++) {
            *(newSegment + i) = *(segment2 + i);
        }
        newPtr = newSegment + size2;
        delete[] segment2;
        segment2 = newSegment;
        size2 += elements;
    }

    table[ptrCount++] = newPtr;
    return newPtr;
}

void WritePointer(int* p, int value) {
    if (p != nullptr) {
        *p = value;
    }
}

int ReadPointer(int* p) {
    if (p != nullptr) {
        return *p;
    }
    return 0;
}

void SetPointer(int* p, int* b) {
    if (p != nullptr && b != nullptr) {
        *p = *b;
    }
}

void FreePointer(int* p) {
    if (p == nullptr) return;

    for (int i = 0; i < ptrCount; i++) {
        if (table[i] == p) {
            table[i] = nullptr;
            *p = 0;
            break;
        }
    }
}

int inputInt(const char* prompt) {
    int val;
    while (true) {
        cout << prompt;
        cin >> val;
        if (cin.fail() || val <= 0) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Ошибка! Введите положительное число" << endl;
        }
        else {
            cin.ignore(10000, '\n');
            return val;
        }
    }
}

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    srand(time(0));

    for (int i = 0; i < 100; i++) {
        table[i] = nullptr;
    }

    cout << "Задание 1" << endl;
    int n = inputInt("Введите размер массива: ");

    int* arr1 = NewPointer(nullptr, n * sizeof(int));

    for (int i = 0; i < n; i++) {
        int val;
        do {
            val = rand() % 201 - 100;
        } while (val == 0);
        WritePointer(arr1 + i, val);
    }

    cout << "Массив: ";
    for (int i = 0; i < n; i++) {
        cout << *(arr1 + i) << " ";
    }
    cout << endl;

    int result = 0;
    for (int i = 1; i < n; i++) {
        int prev = *(arr1 + i - 1);
        int curr = *(arr1 + i);

        if ((prev > 0 && curr > 0) || (prev < 0 && curr < 0)) {
            result = i + 1;
            break;
        }
    }

    if (result == 0) {
        cout << "Результат: 0" << endl;
    }
    else {
        cout << "Результат: " << result << endl;
    }

    cout << "\nЗадание 2" << endl;
    int m = inputInt("Введите размер массива: ");

    int* arr2 = NewPointer(nullptr, m * sizeof(int));

    for (int i = 0; i < m; i++) {
        WritePointer(arr2 + i, rand() % 21 - 10);
    }

    cout << "Массив: ";
    for (int i = 0; i < m; i++) {
        cout << *(arr2 + i) << " ";
    }
    cout << endl;

    int* firstZero = nullptr;
    for (int i = 0; i < m; i++) {
        if (*(arr2 + i) == 0) {
            firstZero = arr2 + i;
            break;
        }
    }

    int sum = 0;
    if (firstZero != nullptr) {
        for (int* p = firstZero + 1; p < arr2 + m; p++) {
            if (*p < 0) {
                sum += -(*p);
            }
            else {
                sum += *p;
            }
        }
    }
    cout << "Сумма модулей после первого нуля: " << sum << endl;
    delete[] segment1;
    delete[] segment2;
    return 0;
}
