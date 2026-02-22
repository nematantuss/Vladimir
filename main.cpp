#include <iostream>
#include <cstring>
#include <cctype>
#include <algorithm>


const int MAX_WORDS = 100000;
const int MAX_WORD_LENGTH = 100;
const int MAX_UNIQUE_WORDS = 50000;


struct Word {
    char text[MAX_WORD_LENGTH];
    int length;
    int id;
    int original_index;
};


struct GroupResult {
    char representative[MAX_WORD_LENGTH];
    int frequency;
};


void normalizeWord(const char* input, char* output) {
    int j = 0;
    for (int i = 0; input[i] != '\0'; i++) {
        char c = tolower(input[i]);
        if ((c >= 'a' && c <= 'z') || c == '\'') {
            output[j++] = c;
        }
    }
    output[j] = '\0';
}

bool areSimilar(const char* word1, const char* word2) {
    int len1 = strlen(word1);
    int len2 = strlen(word2);

    if (len1 == 1 || len2 == 1) {
        return false;
    }

    // Если слова одинаковы
    if (strcmp(word1, word2) == 0) {
        return true;
    }

    if (len1 == len2) {
        int diffCount = 0;
        for (int i = 0; i < len1; i++) {
            if (word1[i] != word2[i]) {
                diffCount++;
                if (diffCount > 1) {
                    return false;
                }
            }
        }
        return diffCount == 1;
    }

    if (abs(len1 - len2) == 1) {
        const char* shortWord;
        const char* longWord;
        int shortLen, longLen;

        if (len1 < len2) {
            shortWord = word1;
            longWord = word2;
            shortLen = len1;
            longLen = len2;
        } else {
            shortWord = word2;
            longWord = word1;
            shortLen = len2;
            longLen = len1;
        }

        // Проверяем, отличается ли длинное добавлением 'e' или 's' в конец
        if (longLen == shortLen + 1) {
            // Сравниваем начало
            bool prefixMatch = true;
            for (int i = 0; i < shortLen; i++) {
                if (shortWord[i] != longWord[i]) {
                    prefixMatch = false;
                    break;
                }
            }
            if (prefixMatch && (longWord[shortLen] == 'e' || longWord[shortLen] == 's')) {
                return true;
            }
        }
    }

    return false;
}


struct DSU {
    int parent[MAX_UNIQUE_WORDS];

    void init(int n) {
        for (int i = 0; i < n; i++) {
            parent[i] = i;
        }
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]]; // Частичная компрессия
            x = parent[x];
        }
        return x;
    }

    void unite(int x, int y) {
        int rootX = find(x);
        int rootY = find(y);
        if (rootX != rootY) {
            parent[rootY] = rootX;
        }
    }
};

int main() {
    // Чтение K
    int K;
    std::cin >> K;
    std::cin.ignore(); // Игонр перевод строки после K


    Word words[MAX_WORDS];
    char uniqueWords[MAX_UNIQUE_WORDS][MAX_WORD_LENGTH];
    int wordCount = 0;
    int uniqueCount = 0;

    // Чтение текста
    char line[10000];
    while (true) {
        std::cin.getline(line, sizeof(line));

        bool isEmpty = true;
        for (int i = 0; line[i] != '\0'; i++) {
            if (!isspace(line[i])) {
                isEmpty = false;
                break;
            }
        }
        if (isEmpty) {
            break;
        }

        // Разбиваем строку на слова
        char* token = strtok(line, " ");
        while (token != NULL) {
            char normalized[MAX_WORD_LENGTH];
            normalizeWord(token, normalized);

            // сохранит
            strcpy(words[wordCount].text, normalized);
            words[wordCount].length = strlen(normalized);
            words[wordCount].id = -1; // потом
            words[wordCount].original_index = wordCount;

            wordCount++;

            token = strtok(NULL, " ");
        }
    }

    // Создаем массив уникальных слов
    for (int i = 0; i < wordCount; i++) {
        bool found = false;
        for (int j = 0; j < uniqueCount; j++) {
            if (strcmp(words[i].text, uniqueWords[j]) == 0) {
                words[i].id = j;
                found = true;
                break;
            }
        }
        if (!found) {
            strcpy(uniqueWords[uniqueCount], words[i].text);
            words[i].id = uniqueCount;
            uniqueCount++;
        }
    }

    DSU dsu;
    dsu.init(uniqueCount);

    for (int i = 0; i < uniqueCount; i++) {
        for (int j = i + 1; j < uniqueCount; j++) {
            if (areSimilar(uniqueWords[i], uniqueWords[j])) {
                dsu.unite(i, j);
            }
        }
    }

    int groupRoots[MAX_UNIQUE_WORDS];
    int groupSizes[MAX_UNIQUE_WORDS] = {0};
    char groupRepresentatives[MAX_UNIQUE_WORDS][MAX_WORD_LENGTH];

    for (int i = 0; i < uniqueCount; i++) {
        groupRoots[i] = dsu.find(i);
    }

    for (int i = 0; i < uniqueCount; i++) {
        int root = groupRoots[i];
        groupSizes[root]++;

        if (groupSizes[root] == 1) {
            strcpy(groupRepresentatives[root], uniqueWords[i]);
        } else {
            if (strcmp(uniqueWords[i], groupRepresentatives[root]) < 0) {
                strcpy(groupRepresentatives[root], uniqueWords[i]);
            }
        }
    }

    int groupFrequencies[MAX_UNIQUE_WORDS] = {0};

    int wordToGroup[MAX_UNIQUE_WORDS];
    for (int i = 0; i < uniqueCount; i++) {
        wordToGroup[i] = groupRoots[i];
    }

    for (int i = 0; i < wordCount; i++) {
        int currentWordId = words[i].id;
        int currentGroup = wordToGroup[currentWordId];

        // проверка соседей в окне K
        int start = i - K;
        if (start < 0) start = 0;

        int end = i + K;
        if (end >= wordCount) end = wordCount - 1;

        bool found = false;
        for (int j = start; j <= end; j++) {
            if (j == i) continue;

            int neighborId = words[j].id;
            int neighborGroup = wordToGroup[neighborId];

            if (neighborGroup == currentGroup) {
                found = true;
                break;
            }
        }

        if (found) {
            groupFrequencies[currentGroup]++;
        }
    }

    GroupResult results[MAX_UNIQUE_WORDS];
    int resultCount = 0;

    bool processed[MAX_UNIQUE_WORDS] = {false};

    for (int i = 0; i < uniqueCount; i++) {
        int root = groupRoots[i];
        if (!processed[root] && groupSizes[root] > 0 && groupFrequencies[root] > 0) {
            strcpy(results[resultCount].representative, groupRepresentatives[root]);
            results[resultCount].frequency = groupFrequencies[root];
            resultCount++;
            processed[root] = true;
        }
    }

    for (int i = 0; i < resultCount - 1; i++) {
        for (int j = 0; j < resultCount - i - 1; j++) {
            bool shouldSwap = false;

            if (results[j].frequency < results[j + 1].frequency) {
                shouldSwap = true;
            } else if (results[j].frequency == results[j + 1].frequency) {
                if (strcmp(results[j].representative, results[j + 1].representative) > 0) {
                    shouldSwap = true;
                }
            }

            if (shouldSwap) {
                GroupResult temp = results[j];
                results[j] = results[j + 1];
                results[j + 1] = temp;
            }
        }
    }

    // вывод
    for (int i = 0; i < resultCount; i++) {
        std::cout << results[i].representative << ": " << results[i].frequency << std::endl;
    }

    return 0;
}
