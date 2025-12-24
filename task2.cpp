#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <random>
#include <chrono>
#include <regex>

using namespace std;
using namespace std::chrono;

struct Product {
    string code;
    int quantity;
    double price;
};

// Параметры
const int NUM_PRODUCTS = 1000000; // количество товаров
const int NUM_THREADS = 8;          // количество потоков
const int CODE_LENGTH = 5;          // длина кода товара

// Для генерации случайных кодов и цен
random_device rd;
mt19937 gen(rd());
uniform_int_distribution<> dis_char('A', 'Z');
uniform_int_distribution<> dis_digit('0', '9');
uniform_int_distribution<> dis_qty(1, 10);
uniform_real_distribution<> dis_price(1.0, 10.0);

// Генерация случайного кода
string randomCode(int length) {
    string code;
    for (int i = 0; i < length; ++i) {
        if (dis_char(gen) % 2 == 0) code += static_cast<char>(dis_char(gen));
        else code += static_cast<char>(dis_digit(gen));
    }
    return code;
}

// Генерация массива товаров
vector<Product> generateProducts(int n) {
    vector<Product> products(n);
    for (int i = 0; i < n; ++i) {
        products[i].code = randomCode(CODE_LENGTH);
        products[i].quantity = dis_qty(gen);
        products[i].price = dis_price(gen);
    }
    return products;
}

// Последовательная обработка
double sequentialSum(const vector<Product>& products, const regex& pattern) {
    double total = 0.0;
    for (const auto& p : products) {
        if (regex_match(p.code, pattern)) { //если код подходит
            total += p.price * p.quantity;
        }
    }
    return total;
}

// Потоковая обработка
double parallelSum(const vector<Product>& products, const regex& pattern) {
    vector<thread> threads;
    vector<double> partialSums(NUM_THREADS, 0.0);
    int chunk = products.size() / NUM_THREADS; //потоки обрабатывают свои диапазоны

    for (int t = 0; t < NUM_THREADS; ++t) {
        int start = t * chunk;
        int end = (t == NUM_THREADS - 1) ? products.size() : (t + 1) * chunk;

        threads.emplace_back([&products, &partialSums, t, start, end, &pattern]() {
            //потоки считают локальную сумму
            double localSum = 0.0;
            for (int i = start; i < end; ++i) {
                if (regex_match(products[i].code, pattern)) {
                    localSum += products[i].price * products[i].quantity;
                }
            }
            partialSums[t] = localSum;
        });
    }

    for (auto& th : threads) th.join();

    //считаем итоговый результат
    double total = 0.0;
    for (double s : partialSums) total += s;
    return total;
}

int main() {
    // Генерация данных
    auto products = generateProducts(NUM_PRODUCTS);

    // Задаём шаблон (на А)
    string patternStr = "^A.*$"; 
    regex pattern(patternStr); //ищем товары

    cout << "Поиск товаров по шаблону: " << patternStr << endl;
    cout << "Количество товаров: " << NUM_PRODUCTS << endl;
    cout << "Количество потоков: " << NUM_THREADS << endl;

    // Последовательная обработка
    auto start = high_resolution_clock::now();
    double seqTotal = sequentialSum(products, pattern);
    auto end = high_resolution_clock::now();
    auto seqTime = duration_cast<milliseconds>(end - start).count();
    cout << "Последовательная сумма: " << seqTotal << endl;
    cout << "Время последовательной обработки (ms): " << seqTime << endl;

    // Параллельная обработка
    start = high_resolution_clock::now();
    double parTotal = parallelSum(products, pattern);
    end = high_resolution_clock::now();
    auto parTime = duration_cast<milliseconds>(end - start).count();
    cout << "Параллельная сумма: " << parTotal << endl;
    cout << "Время многопоточной обработки (ms): " << parTime << endl;

    return 0;
}