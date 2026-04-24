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

ListNode* deserialize(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "File open error: " << filename << std::endl;
        return nullptr;
    }

    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    ListNode* prevNode = nullptr;
    std::string line;

    // Массив для хранения rand индексов
    int* randIndices = nullptr;
    int capacity = 64;
    int size = 0;
    randIndices = new int[capacity];

    // Читаем файл построчно
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        size_t semicolonPos = line.rfind(';');
        if (semicolonPos == std::string::npos) continue;

        std::string data = line.substr(0, semicolonPos);
        
        // Проверка на ограничение длины data
        if (data.length() > MAX_DATA_LENGTH) {
            std::cerr << "Error: data exceeds maximum length of " << MAX_DATA_LENGTH << " symbols (" << data.length() << ")" << std::endl;
            delete[] randIndices;
            while (head) {
                ListNode* next = head->next;
                delete head;
                head = next;
            }
            return nullptr;
        }
        
        int randIndex = std::stoi(line.substr(semicolonPos + 1));

        // Расширяем массив если конец достигнут
        if (size >= capacity) {
            capacity *= 2;
            int* newArray = new int[capacity];
            for (int i = 0; i < size; ++i) {
                newArray[i] = randIndices[i];
            }
            delete[] randIndices;
            randIndices = newArray;
        }

        // Создаем узел
        ListNode* node = new ListNode();
        node->data = data;
        node->prev = prevNode;
        
        // Для прошлого узла ставим next на текущий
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


void serialize(ListNode* head, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "File create error: " << filename << std::endl;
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

    // Первый проход - создаем массив указателей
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

        // Записываем индекс случайного указателя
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
    std::cout << "Serialization completed. Total nodes: " << nodeCount << std::endl;
}

// Функция для десериализации
ListNode* loadFromBinary(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "File open error: " << filename << std::endl;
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
    int* randIndices = new int[nodeCount]; // Временный массив для индексов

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
    int index = 0;
    while (current) {
        if (randIndices[index] >= 0 && randIndices[index] < nodeCount) {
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

void restoreToTextFile(ListNode* head, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "File create error: " << filename << std::endl;
        return;
    }

    // Первый проход - считаем узлы
    int nodeCount = 0;
    ListNode* current = head;
    while (current) {
        ++nodeCount;
        current = current->next;
    }

    // Создаем массив указателей (только для преобразования индекса в указатель)
    ListNode** nodeArray = new ListNode*[nodeCount];
    current = head;
    int index = 0;
    while (current) {
        nodeArray[index++] = current;
        current = current->next;
    }

    // Второй проход - записываем в файл
    current = head;
    index = 0;
    while (current) {
        // Определяем индекс rand указателя
        int randIndex = -1;
        if (current->rand) {
            for (int i = 0; i < nodeCount; ++i) {
                if (nodeArray[i] == current->rand) {
                    randIndex = i;
                    break;
                }
            }
        }
        
        // Записываем в формате: data;rand_index
        file << current->data << ";" << randIndex;
        
        current = current->next;
        ++index;
        
        // Добавляем newline только если не последний элемент
        if (current) {
            file << "\n";
        }
    }

    delete[] nodeArray;
    file.close();
    std::cout << "Restored text file: " << filename << std::endl;
}

// Функция для вывода списка (для отладки)
void printList(ListNode* head) {
    int index = 0;
    ListNode* current = head;
    while (current) {
        int randIdx = -1;
        if (current->rand) {
            // Находим индекс rand указателя
            ListNode* temp = head;
            randIdx = 0;
            while (temp && temp != current->rand) {
                ++randIdx;
                temp = temp->next;
            }
            if (temp != current->rand) randIdx = -1;
        }
        std::cout << "Node " << index << ": data=\"" << current->data 
                  << "\", rand=" << randIdx << std::endl;
        current = current->next;
        ++index;
    }
}

// Освобождение памяти
void freeList(ListNode* head) {
    while (head) {
        ListNode* next = head->next;
        delete head;
        head = next;
    }
}

int main() {
    const std::string inputFile = "inlet.in";
    const std::string outputFile = "outlet.out";
    const std::string originalFile = "original.in";

    std::cout << "=== Loading data from " << inputFile << " ===" << std::endl;
    
    // Десериализация (чтение из текстового файла и построение списка)
    ListNode* head = deserialize(inputFile);
    
    if (!head) {
        std::cerr << "Unable to deserialize data" << std::endl;
        return 1;
    }

    std::cout << "\n=== Built list ===" << std::endl;
    printList(head);

    // Сериализация в бинарный файл
    std::cout << "\n=== Serialization to " << outputFile << " ===" << std::endl;
    serialize(head, outputFile);

    // Освобождаем память
    freeList(head);

    // Десериализация обратно (проверка)
    std::cout << "\n=== Loading from " << outputFile << " ===" << std::endl;
    ListNode* restored = loadFromBinary(outputFile);
    
    if (restored) {
        std::cout << "\n=== Restored list ===" << std::endl;
        printList(restored);
        
        // Восстанавливаем оригинальный текстовый файл
        std::cout << "\n=== Restoring " << originalFile << " ===" << std::endl;
        restoreToTextFile(restored, originalFile);
        
        freeList(restored);
    }

    return 0;
}