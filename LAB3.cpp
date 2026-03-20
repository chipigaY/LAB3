#include <iostream>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <cstring>
#include <iomanip>
using namespace std;

struct MemoryBlock {
    void* address;
    size_t size;
    int segmentId;
    bool isFree;
};

struct MemorySegment {
    char* data;
    size_t totalSize;
    size_t usedSize;
    int id;
    MemoryBlock blocks[100];
    int blockCount;
};

struct PointerInfo {
    void* ptr;
    int segmentId;
    size_t offset;
    size_t size;
    bool isValid;
};

MemorySegment segment1;
MemorySegment segment2;
PointerInfo pointers[100];
int pointerCount = 0;

void initSegments() {
    segment1.totalSize = 1024;
    segment1.usedSize = 0;
    segment1.id = 1;
    segment1.data = new char[segment1.totalSize];
    segment1.blockCount = 0;

    segment2.totalSize = 2048;
    segment2.usedSize = 0;
    segment2.id = 2;
    segment2.data = new char[segment2.totalSize];
    segment2.blockCount = 0;

    for (int i = 0; i < 100; i++) {
        pointers[i].isValid = false;
    }
    pointerCount = 0;
}

void* NewPointer(void*& p, size_t bytes) {
    if (bytes == 0) bytes = sizeof(int);

    MemorySegment* selected = nullptr;

    if (segment1.usedSize + bytes <= segment1.totalSize) {
        selected = &segment1;
    }
    else if (segment2.usedSize + bytes <= segment2.totalSize) {
        selected = &segment2;
    }
    else {
        cout << "Критическая ошибка: недостаточно памяти в обоих сегментах!\n";
        cout << "Segment1: свободно " << (segment1.totalSize - segment1.usedSize) << " байт\n";
        cout << "Segment2: свободно " << (segment2.totalSize - segment2.usedSize) << " байт\n";
        cout << "Запрошено: " << bytes << " байт\n";
        return nullptr;
    }

    char* allocatedAddr = selected->data + selected->usedSize;

    MemoryBlock block;
    block.address = allocatedAddr;
    block.size = bytes;
    block.segmentId = selected->id;
    block.isFree = false;

    selected->blocks[selected->blockCount++] = block;
    selected->usedSize += bytes;

    PointerInfo info;
    info.ptr = allocatedAddr;
    info.segmentId = selected->id;
    info.offset = selected->usedSize - bytes;
    info.size = bytes;
    info.isValid = true;

    pointers[pointerCount++] = info;

    p = allocatedAddr;
    cout << "Память выделена: " << bytes << " байт в сегменте " << selected->id
        << " по адресу " << allocatedAddr << endl;

    return p;
}

void WritePointer(void* p, void* value, size_t size) {
    if (p == nullptr) {
        cout << "Ошибка: попытка записи в nullptr\n";
        return;
    }

    bool validPointer = false;
    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].ptr == p && pointers[i].isValid) {
            validPointer = true;
            if (size > pointers[i].size) {
                cout << "Ошибка: размер данных превышает размер выделенной памяти\n";
                return;
            }
            break;
        }
    }

    if (!validPointer) {
        cout << "Ошибка: попытка записи в невалидный указатель\n";
        return;
    }

    memcpy(p, value, size);
    cout << "Записано " << size << " байт по адресу " << p << endl;
}

void* ReadPointer(void* p) {
    if (p == nullptr) {
        cout << "Ошибка: попытка чтения из nullptr\n";
        return nullptr;
    }

    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].ptr == p && pointers[i].isValid) {
            cout << "Чтение из адреса " << p << " (сегмент " << pointers[i].segmentId
                << ", смещение " << pointers[i].offset << ")\n";
            return p;
        }
    }

    cout << "Ошибка: попытка чтения из невалидного указателя\n";
    return nullptr;
}

void SetPointer(void* p, void* b) {
    if (p == nullptr || b == nullptr) {
        cout << "Ошибка: один из указателей nullptr\n";
        return;
    }

    PointerInfo* destInfo = nullptr;
    PointerInfo* srcInfo = nullptr;

    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].ptr == p && pointers[i].isValid) {
            destInfo = &pointers[i];
        }
        if (pointers[i].ptr == b && pointers[i].isValid) {
            srcInfo = &pointers[i];
        }
    }

    if (!destInfo) {
        cout << "Ошибка: целевой указатель невалидный\n";
        return;
    }
    if (!srcInfo) {
        cout << "Ошибка: исходный указатель невалидный\n";
        return;
    }

    size_t copySize = min(destInfo->size, srcInfo->size);
    memcpy(p, b, copySize);

    cout << "Скопировано " << copySize << " байт из адреса " << b
        << " в адрес " << p << endl;
}

void FreePointer(void* p) {
    if (p == nullptr) return;

    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].ptr == p && pointers[i].isValid) {
            MemorySegment* seg = (pointers[i].segmentId == 1) ? &segment1 : &segment2;

            cout << "Освобождение памяти по адресу " << p
                << " из сегмента " << seg->id << endl;

            for (int j = 0; j < seg->blockCount; j++) {
                if (seg->blocks[j].address == p) {
                    seg->blocks[j].isFree = true;

                    if (j == seg->blockCount - 1) {
                        seg->usedSize -= seg->blocks[j].size;
                        seg->blockCount--;
                    }
                    break;
                }
            }

            pointers[i].isValid = false;

            memset(p, 0, pointers[i].size);

            cout << "Память успешно освобождена\n";
            return;
        }
    }

    cout << "Предупреждение: попытка освободить невалидный указатель\n";
}

void showMemoryStatus() {
    cout << "\n=== СОСТОЯНИЕ ПАМЯТИ ===\n";
    cout << "Сегмент 1: всего " << segment1.totalSize << " байт, использовано "
        << segment1.usedSize << " байт, свободно "
        << (segment1.totalSize - segment1.usedSize) << " байт\n";
    cout << "Активных блоков в сегменте 1: " << segment1.blockCount << "\n";

    for (int i = 0; i < segment1.blockCount; i++) {
        cout << "  Блок " << i + 1 << ": адрес " << segment1.blocks[i].address
            << ", размер " << segment1.blocks[i].size << " байт, "
            << (segment1.blocks[i].isFree ? "свободен" : "занят") << "\n";
    }

    cout << "Сегмент 2: всего " << segment2.totalSize << " байт, использовано "
        << segment2.usedSize << " байт, свободно "
        << (segment2.totalSize - segment2.usedSize) << " байт\n";
    cout << "Активных блоков в сегменте 2: " << segment2.blockCount << "\n";

    for (int i = 0; i < segment2.blockCount; i++) {
        cout << "  Блок " << i + 1 << ": адрес " << segment2.blocks[i].address
            << ", размер " << segment2.blocks[i].size << " байт, "
            << (segment2.blocks[i].isFree ? "свободен" : "занят") << "\n";
    }

    cout << "Активных указателей: " << pointerCount << "\n";
    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].isValid) {
            cout << "  Указатель " << i + 1 << ": адрес " << pointers[i].ptr
                << ", сегмент " << pointers[i].segmentId
                << ", смещение " << pointers[i].offset
                << ", размер " << pointers[i].size << " байт\n";
        }
    }
    cout << "========================\n";
}

void demoLeak() {
    cout << "\n=== ДЕМОНСТРАЦИЯ УТЕЧКИ ПАМЯТИ ===\n";

    int* p1 = nullptr;
    NewPointer((void*&)p1, sizeof(int));

    int value = 42;
    WritePointer(p1, &value, sizeof(int));
    cout << "Значение по p1: " << *(int*)ReadPointer(p1) << endl;

    int* oldP = p1;
    cout << "Старый адрес: " << oldP << endl;

    int* p2 = nullptr;
    NewPointer((void*&)p2, sizeof(int));

    value = 100;
    WritePointer(p2, &value, sizeof(int));

    p1 = p2;

    cout << "Новое значение по p1: " << *(int*)ReadPointer(p1) << endl;
    cout << "Старая память по адресу " << oldP
        << " всё ещё занята, но указатель на неё потерян - это УТЕЧКА!\n";

    showMemoryStatus();

    FreePointer(p2);
}

template<typename T>
void processArray(T* arr, int n, int taskNum) {
    cout << "\nОбработка массива из " << n << " элементов\n";
    cout << "Исходный массив: ";
    for (int i = 0; i < n; i++) {
        cout << *(arr + i) << " ";
    }
    cout << endl;

    if (taskNum == 1) {
        int lastNegativeIndex = -1;
        for (int i = n - 1; i >= 0; i--) {
            if (*(arr + i) < 0) {
                lastNegativeIndex = i;
                break;
            }
        }

        if (lastNegativeIndex == -1) {
            cout << "В массиве нет отрицательных элементов\n";
            cout << "Сумма целых частей после последнего отрицательного: 0\n";
        }
        else {
            int sum = 0;
            cout << "Последний отрицательный элемент: " << *(arr + lastNegativeIndex)
                << " на позиции " << lastNegativeIndex + 1 << endl;
            cout << "Элементы после него: ";
            for (int i = lastNegativeIndex + 1; i < n; i++) {
                cout << *(arr + i) << " ";
                sum += static_cast<int>(*(arr + i));
            }
            cout << "\nСумма целых частей: " << sum << endl;
        }
    }
    else {
        T maxVal = *arr;
        int maxPos = 0;
        for (int i = 1; i < n; i++) {
            if (*(arr + i) > maxVal) {
                maxVal = *(arr + i);
                maxPos = i;
            }
        }
        cout << "Максимальный элемент: " << maxVal << " на позиции " << maxPos + 1 << endl;
    }
}

void task1() {
    cout << "\n========== ЗАДАНИЕ 1 ==========\n";
    cout << "Вещественный массив, сумма целых частей после последнего отрицательного\n";

    int n;
    while (true) {
        cout << "Введите размер массива N (положительное число): ";
        cin >> n;
        if (cin.fail() || n <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите положительное целое число.\n";
        }
        else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            break;
        }
    }

    float* arr = nullptr;
    if (NewPointer((void*&)arr, n * sizeof(float)) == nullptr) {
        cout << "Не удалось выделить память для массива\n";
        return;
    }

    srand(static_cast<unsigned int>(time(nullptr)));
    for (int i = 0; i < n; i++) {
        float val = (rand() % 200 - 100) / 10.0f;
        WritePointer(arr + i, &val, sizeof(float));
    }

    processArray(arr, n, 1);

    FreePointer(arr);
    cout << "Память массива освобождена\n";
}

void task2() {
    cout << "\n========== ЗАДАНИЕ 2 ==========\n";
    cout << "Целочисленный массив, поиск максимального элемента\n";

    int n;
    while (true) {
        cout << "Введите размер массива N (положительное число): ";
        cin >> n;
        if (cin.fail() || n <= 0) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите положительное целое число.\n";
        }
        else {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            break;
        }
    }

    int* arr = nullptr;
    if (NewPointer((void*&)arr, n * sizeof(int)) == nullptr) {
        cout << "Не удалось выделить память для массива\n";
        return;
    }

    srand(static_cast<unsigned int>(time(nullptr)));
    for (int i = 0; i < n; i++) {
        int val = rand() % 101 - 50;
        WritePointer(arr + i, &val, sizeof(int));
    }

    processArray(arr, n, 2);

    FreePointer(arr);
    cout << "Память массива освобождена\n";
}

void cleanup() {
    cout << "\nОчистка всей выделенной памяти...\n";

    for (int i = 0; i < pointerCount; i++) {
        if (pointers[i].isValid) {
            FreePointer(pointers[i].ptr);
        }
    }

    delete[] segment1.data;
    delete[] segment2.data;

    cout << "Память очищена\n";
}

int main() {
    cout << "   ЛАБОРАТОРНАЯ РАБОТА: УКАЗАТЕЛИ\n";
    cout << "   Вариант 28\n";

    initSegments();

    int choice;
    do {
        cout << "\n========== МЕНЮ ==========\n";
        cout << "1. Задание 1 (вещественный массив)\n";
        cout << "2. Задание 2 (целочисленный массив)\n";
        cout << "3. Показать состояние памяти\n";
        cout << "4. Демонстрация утечки памяти\n";
        cout << "5. Выход\n";
        cout << "Ваш выбор: ";

        cin >> choice;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите число от 1 до 5.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
        case 1:
            task1();
            break;
        case 2:
            task2();
            break;
        case 3:
            showMemoryStatus();
            break;
        case 4:
            demoLeak();
            break;
        case 5:
            cout << "Завершение программы\n";
            cleanup();
            break;
        default:
            cout << "Неверный выбор! Введите число от 1 до 5.\n";
        }
    } while (choice != 5);

    return 0;
}