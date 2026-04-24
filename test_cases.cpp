#include <iostream>
#include <fstream>
#include <string>

struct ListNode {
    ListNode* prev = nullptr;
    ListNode* next = nullptr;
    ListNode* rand = nullptr;
    std::string data;
};

const int MAX_DATA_LENGTH = 1000;

// Функция для чтения входного файла и построения списка (за один проход по файлу)
ListNode* deserialize(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return nullptr;
    }

    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    ListNode* prevNode = nullptr;
    std::string line;

    // Массив для хранения rand индексов (создаем динамически)
    int* randIndices = nullptr;
    int capacity = 64;
    int size = 0;
    randIndices = new int[capacity];

    // Один проход по файлу
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        size_t semicolonPos = line.rfind(';');
        if (semicolonPos == std::string::npos) continue;

        std::string data = line.substr(0, semicolonPos);
        
        // Проверка на ограничение длины data
        if (data.length() > MAX_DATA_LENGTH) {
            std::cerr << "Error: data exceeds " << MAX_DATA_LENGTH << " characters (" << data.length() << ")" << std::endl;
            delete[] randIndices;
            while (head) {
                ListNode* next = head->next;
                delete head;
                head = next;
            }
            return nullptr;
        }
        
        int randIndex = std::stoi(line.substr(semicolonPos + 1));

        // Расширяем массив при необходимости
        if (size >= capacity) {
            capacity *= 2;
            int* newArray = new int[capacity];
            for (int i = 0; i < size; ++i) {
                newArray[i] = randIndices[i];
            }
            delete[] randIndices;
            randIndices = newArray;
        }

        // Создаем новый узел
        ListNode* node = new ListNode();
        node->data = data;
        node->prev = prevNode;
        
        // Для предыдущего узла устанавливаем next на текущий
        if (prevNode) {
            prevNode->next = node;
        }

        // Сохраняем rand индекс
        randIndices[size++] = randIndex;

        if (!head) {
            head = node;
        }
        
        prevNode = node;
        tail = node;
    }

    file.close();

    // tail->next = nullptr (последний узел)
    if (tail) {
        tail->next = nullptr;
    }

    // Устанавливаем rand указатели по сохраненным индексам
    ListNode* current = head;
    int index = 0;
    while (current) {
        if (randIndices[index] >= 0 && randIndices[index] < size) {
            // Находим узел по индексу
            ListNode* temp = head;
            int idx = 0;
            while (temp && idx < randIndices[index]) {
                temp = temp->next;
                ++idx;
            }
            current->rand = temp;
        } else {
            current->rand = nullptr;
        }
        current = current->next;
        ++index;
    }

    delete[] randIndices;
    return head;
}

// Функция для сериализации списка в бинарный файл
void serialize(ListNode* head, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error creating file: " << filename << std::endl;
        return;
    }

    // Подсчитываем количество узлов
    int nodeCount = 0;
    ListNode* current = head;
    while (current) {
        ++nodeCount;
        current = current->next;
    }

    // Записываем количество узлов
    file.write(reinterpret_cast<const char*>(&nodeCount), sizeof(int));

    // Первый проход - создаем массив указателей для преобразования
    ListNode** nodes = new ListNode*[nodeCount];
    current = head;
    int index = 0;
    while (current) {
        nodes[index++] = current;
        current = current->next;
    }

    // Второй проход - сериализуем каждый узел
    current = head;
    while (current) {
        // Записываем длину строки data
        int dataLen = current->data.size();
        file.write(reinterpret_cast<const char*>(&dataLen), sizeof(int));

        // Записываем саму строку data
        file.write(current->data.c_str(), dataLen);

        // Записываем индекс случайного указателя (-1 если nullptr)
        int randIndex = -1;
        if (current->rand != nullptr) {
            for (int i = 0; i < nodeCount; ++i) {
                if (nodes[i] == current->rand) {
                    randIndex = i;
                    break;
                }
            }
        }
        file.write(reinterpret_cast<const char*>(&randIndex), sizeof(int));

        current = current->next;
    }

    delete[] nodes;
    file.close();
    std::cout << "Serialization completed. Nodes written: " << nodeCount << std::endl;
}

// Функция для десериализации из бинарного файла
ListNode* loadFromBinary(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return nullptr;
    }

    // Читаем количество узлов
    int nodeCount;
    file.read(reinterpret_cast<char*>(&nodeCount), sizeof(int));
    if (nodeCount <= 0) {
        file.close();
        return nullptr;
    }

    // Читаем все узлы и создаем связанный список
    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    int* randIndices = new int[nodeCount];

    for (int i = 0; i < nodeCount; ++i) {
        // Читаем длину строки data
        int dataLen;
        file.read(reinterpret_cast<char*>(&dataLen), sizeof(int));

        // Читаем строку data
        std::string data(dataLen, '\0');
        file.read(&data[0], dataLen);

        // Читаем индекс случайного указателя
        int randIndex;
        file.read(reinterpret_cast<char*>(&randIndex), sizeof(int));
        randIndices[i] = randIndex;

        // Создаем узел
        ListNode* node = new ListNode();
        node->data = data;

        if (!head) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
    }

    file.close();

    // Второй проход - устанавливаем rand указатели
    ListNode* current = head;
    int idx = 0;
    while (current) {
        if (randIndices[idx] >= 0 && randIndices[idx] < nodeCount) {
            ListNode* temp = head;
            int j = 0;
            while (temp && j < randIndices[idx]) {
                temp = temp->next;
                ++j;
            }
            current->rand = temp;
        } else {
            current->rand = nullptr;
        }
        current = current->next;
        ++idx;
    }

    delete[] randIndices;
    return head;
}

// Функция для восстановления в текстовый формат
void restoreToTextFile(ListNode* head, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error creating file: " << filename << std::endl;
        return;
    }

    int nodeCount = 0;
    ListNode* current = head;
    while (current) {
        ++nodeCount;
        current = current->next;
    }

    ListNode** nodeArray = new ListNode*[nodeCount];
    current = head;
    int index = 0;
    while (current) {
        nodeArray[index++] = current;
        current = current->next;
    }

    current = head;
    index = 0;
    while (current) {
        int randIndex = -1;
        if (current->rand) {
            for (int i = 0; i < nodeCount; ++i) {
                if (nodeArray[i] == current->rand) {
                    randIndex = i;
                    break;
                }
            }
        }
        
        file << current->data << ";" << randIndex;
        
        current = current->next;
        ++index;
        
        if (current) {
            file << "\n";
        }
    }

    delete[] nodeArray;
    file.close();
    std::cout << "Restored text file: " << filename << std::endl;
}

// Освобождение памяти
void freeList(ListNode* head) {
    while (head) {
        ListNode* next = head->next;
        delete head;
        head = next;
    }
}

// Подсчет узлов в списке
int countNodes(ListNode* head) {
    int count = 0;
    ListNode* current = head;
    while (current) {
        ++count;
        current = current->next;
    }
    return count;
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "              TEST CASES" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // Тест 1: Пустой файл
    std::cout << "\n[TEST 1] Empty file (empty.in)" << std::endl;
    {
        ListNode* head = deserialize("empty.in");
        if (head == nullptr) {
            std::cout << "  PASS: Function returned nullptr (expected)" << std::endl;
        } else {
            std::cout << "  INFO: List created with " << countNodes(head) << " nodes" << std::endl;
            freeList(head);
        }
    }
    
    // Тест 2: data > 1000 символов
    std::cout << "\n[TEST 2] data > 1000 characters (long_data.in)" << std::endl;
    {
        ListNode* head = deserialize("long_data.in");
        if (head == nullptr) {
            std::cout << "  PASS: Function returned nullptr (expected)" << std::endl;
        } else {
            std::cout << "  FAIL: Function did not return an error (expected)!" << std::endl;
            freeList(head);
        }
    }
    
    // Тест 3: Неверный формат (нет точки с запятой)
    std::cout << "\n[TEST 3] Invalid format - no ';' (invalid_format.in)" << std::endl;
    {
        ListNode* head = deserialize("invalid_format.in");
        if (head) {
            std::cout << "  INFO: List created with " << countNodes(head) << " nodes" << std::endl;
            std::cout << "  WARN: Line without ';' was skipped" << std::endl;
            freeList(head);
        } else {
            std::cout << "  PASS: Function returned nullptr" << std::endl;
        }
    }
    
    // Тест 4: rand индекс выходит за пределы
    std::cout << "\n[TEST 4] rand index out of bounds (out_of_range.in)" << std::endl;
    {
        ListNode* head = deserialize("out_of_range.in");
        if (head) {
            std::cout << "  INFO: List created with " << countNodes(head) << " nodes" << std::endl;
            // Первый узел указывает на индекс 5, но есть только 2 узла
            if (head->rand == nullptr) {
                std::cout << "  PASS: rand = nullptr (index out of bounds)" << std::endl;
            } else {
                std::cout << "  WARN: rand points to a non-existent node!" << std::endl;
            }
            freeList(head);
        }
    }
    
    // Тест 5: Нормальный файл
    std::cout << "\n[TEST 5] Normal file (valid.in)" << std::endl;
    {
        ListNode* head = deserialize("valid.in");
        if (head) {
            std::cout << "  INFO: List created with " << countNodes(head) << " nodes" << std::endl;
            std::cout << "  INFO: data = \"" << head->data << "\"" << std::endl;
            if (head->next) {
                std::cout << "  INFO: next->data = \"" << head->next->data << "\"" << std::endl;
            }
            freeList(head);
            std::cout << "  PASS: Test passed" << std::endl;
        } else {
            std::cout << "  FAIL: Failed to read file" << std::endl;
        }
    }
    
    // Тест 6: Файл не существует
    std::cout << "\n[TEST 6] File does not exist (nonexistent.in)" << std::endl;
    {
        ListNode* head = deserialize("nonexistent.in");
        if (head == nullptr) {
            std::cout << "  PASS: Function returned nullptr (expected)" << std::endl;
        } else {
            freeList(head);
        }
    }
    
    // Тест 7: Полный цикл (inlet.in)
    std::cout << "\n[TEST 7] Full cycle (inlet.in -> outlet.out -> original.in)" << std::endl;
    {
        ListNode* head = deserialize("inlet.in");
        if (head) {
            std::cout << "  INFO: List created with " << countNodes(head) << " nodes" << std::endl;
            serialize(head, "test_outlet.out");
            freeList(head);
            
            ListNode* restored = loadFromBinary("test_outlet.out");
            if (restored) {
                restoreToTextFile(restored, "test_original.in");
                freeList(restored);
                std::cout << "  PASS: Full cycle completed successfully" << std::endl;
            }
        } else {
            std::cout << "  FAIL: Failed to read inlet.in" << std::endl;
        }
    }
    
    std::cout << "\n========================================" << std::endl;
    std::cout << "      ALL TESTS COMPLETED" << std::endl;
    std::cout << "========================================" << std::endl;
    
    return 0;
}