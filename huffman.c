#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SYMB 256 // все возможные символы

// Узел дерева Хаффмана
typedef struct Node {
    unsigned char symbol;
    int freq;
    struct Node *left;
    struct Node *right;
} Node;

// Простая куча для выбора узлов с минимальной частотой
typedef struct {
    Node* arr[MAX_SYMB];
    int size;
} MinHeap;


// создание узла
Node* create_node(unsigned char sym, int freq, Node* l, Node* r) {
    Node* n = (Node*)malloc(sizeof(Node));
    n->symbol = sym;
    n->freq = freq;
    n->left = l;
    n->right = r;
    return n;
}

// инициализация кучи
void heap_init(MinHeap* h) {
    h->size = 0;
}

// вставка узла в кучу
void heap_push(MinHeap* h, Node* n) {
    int i = h->size;
    h->arr[h->size++] = n;

    // двигается вверх, если нужно
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->arr[parent]->freq <= h->arr[i]->freq)
            break;
        Node* temp = h->arr[parent];
        h->arr[parent] = h->arr[i];
        h->arr[i] = temp;
        i = parent;
    }
}

// достется минимальный элемент
Node* heap_pop(MinHeap* h) {
    Node* min = h->arr[0];
    h->size--;
    h->arr[0] = h->arr[h->size];

    int i = 0;

    while (1) {
        int left = 2*i + 1;
        int right = left + 1;
        int small = i;

        if (left < h->size && h->arr[left]->freq < h->arr[small]->freq)
            small = left;

        if (right < h->size && h->arr[right]->freq < h->arr[small]->freq)
            small = right;

        if (small == i) break;

        Node* temp = h->arr[i];
        h->arr[i] = h->arr[small];
        h->arr[small] = temp;

        i = small;
    }

    return min;
}

// Создание дерева
Node* build_tree(int freq[]) {
    MinHeap h;
    heap_init(&h);

    // создание листьев
    for (int i = 0; i < MAX_SYMB; i++) {
        if (freq[i] > 0) {
            heap_push(&h, create_node(i, freq[i], NULL, NULL));
        }
    }

    // объединие двух самых маленьких
    while (h.size > 1) {
        Node* a = heap_pop(&h);
        Node* b = heap_pop(&h);

        Node* parent = create_node(0, a->freq + b->freq, a, b);
        heap_push(&h, parent);
    }

    return heap_pop(&h);
}

// создание кодов символов
void make_codes(Node* root, char codes[][256], char* buf, int depth) {
    if (!root->left && !root->right) {
        buf[depth] = '\0';
        strcpy(codes[root->symbol], buf);
        return;
    }
    buf[depth] = '0';
    make_codes(root->left, codes, buf, depth + 1);

    buf[depth] = '1';
    make_codes(root->right, codes, buf, depth + 1);
}

// кодирование файла
void encode_file(const char* input, const char* output, char codes[][256]) {
    FILE* fin = fopen(input, "rb");
    FILE* fout = fopen(output, "wb");

    int bit_count = 0;
    unsigned char byte = 0;

    int c;
    while ((c = fgetc(fin)) != EOF) {
        char* code = codes[c];
        for (int i = 0; code[i]; i++) {
            byte = (byte << 1) | (code[i] == '1');
            bit_count++;
            if (bit_count == 8) {
                fwrite(&byte, 1, 1, fout);
                bit_count = 0;
                byte = 0;
            }
        }
    }

    // записывание хвоста, если остался
    if (bit_count > 0) {
        byte <<= (8 - bit_count);
        fwrite(&byte, 1, 1, fout);
    }

    fclose(fin);
    fclose(fout);
}

// декодирование
void decode_file(const char* input, const char* output, Node* root, int orig_size) {
    FILE* fin = fopen(input, "rb");
    FILE* fout = fopen(output, "wb");

    Node* cur = root;
    int written = 0;
    int c;

    while ((c = fgetc(fin)) != EOF && written < orig_size) {
        for (int i = 7; i >= 0; i--) {
            int bit = (c >> i) & 1;
            cur = bit ? cur->right : cur->left;

            if (!cur->left && !cur->right) {
                fputc(cur->symbol, fout);
                written++;
                cur = root;
                if (written == orig_size)
                    break;
            }
        }
    }

    fclose(fin);
    fclose(fout);
}



int main() {
    char input_file[] = "input.txt";
    char encoded_file[] = "encoded.bin";
    char decoded_file[] = "decoded.txt";

    int freq[MAX_SYMB] = {0};
    int c, size = 0;

    // читаю входной файл и считаю частоты
    FILE* fin = fopen(input_file, "rb");
    if (!fin) {
        printf("Не нашел input.txt\n");
        return 1;
    }

    while ((c = fgetc(fin)) != EOF) {
        freq[c]++;
        size++;
    }
    fclose(fin);

    // создание дерева
    Node* root = build_tree(freq);

    // создание кодов
    char codes[MAX_SYMB][256] = {0};
    char buf[256];
    make_codes(root, codes, buf, 0);

    // кодирование
    encode_file(input_file, encoded_file, codes);

    // декодирование
    decode_file(encoded_file, decoded_file, root, size);

    printf("Файл decoded.txt должен совпасть с input.txt.\n");

    return 0;
}