#include <iostream>
#include <thread>
#include <random>
#include <chrono>
#include <string>
#include <mutex>
#include <vector>
#include <barrier>
#include <atomic>
#include <condition_variable>
#include <semaphore>

using namespace std;
using namespace std::chrono;

const int THREAD_COUNT = 100;
const int SYMBOL_COUNT = 15;

// Генерация случайной строки ASCII
string generateChars(int count) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(32, 126);

    string result;
    for (int i = 0; i < count; ++i) {
        result += static_cast<char>(dis(gen));
    }
    return result;
}

//Mutex
mutex mtx;

void mutexWorker(int id) {
    lock_guard<mutex> lock(mtx); //гарантирует что один поток
    string s = generateChars(SYMBOL_COUNT);
}

// Semaphore

counting_semaphore<1> sem(1); //максимум 1 поток

void semaphoreWorker(int id) {
    sem.acquire(); //захват ресурса
    string s = generateChars(SYMBOL_COUNT);
    sem.release(); //освобождение ресурса
}

// SpinLock
atomic_flag spinLock = ATOMIC_FLAG_INIT;

void spinLockWorker(int id) {
    while (spinLock.test_and_set(memory_order_acquire)) {}
    string s = generateChars(SYMBOL_COUNT);
    spinLock.clear(memory_order_release);
}

//SpinWait уступает выполнение другим потокам при ожидании
class SpinWait {
    atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        while (flag.test_and_set(memory_order_acquire)) {
            this_thread::yield();
        }
    }
    void unlock() {
        flag.clear(memory_order_release);
    }
};

SpinWait spinWait;

void spinWaitWorker(int id) {
    spinWait.lock();
    string s = generateChars(SYMBOL_COUNT);
    spinWait.unlock();
}

//Monitor ждет пока ресурс не занят

mutex monitorMutex;
condition_variable cv;
bool busy = false;

void monitorWorker(int id) {
    {
        unique_lock<mutex> lock(monitorMutex);
        cv.wait(lock, [] { return !busy; });
        busy = true;
    }

    string s = generateChars(SYMBOL_COUNT);

    {
        lock_guard<mutex> lock(monitorMutex);
        busy = false;
        cv.notify_one();
    }
}

//Barrier все потоки ждут пока другие дойдут до барьера
mutex barrierOut;

void barrierWorker(int id, barrier<>& bar) {
    bar.arrive_and_wait();
    lock_guard<mutex> lock(barrierOut);
    string s = generateChars(SYMBOL_COUNT);
}

//Функция тестирования
template<typename Func>
void test(const string& name, Func f) {
    vector<thread> threads;
    auto start = high_resolution_clock::now(); //замеряем время

    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads.emplace_back(f, i); //выполняет функцию
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = high_resolution_clock::now();
    auto time = duration_cast<microseconds>(end - start);

    cout << name << " время (мкс): " << time.count() << endl;
}

int main() {

    cout << " Synchronization primitives benchmark " << endl;

    test("Mutex", mutexWorker);
    test("Semaphore", semaphoreWorker);
    test("SpinLock", spinLockWorker);
    test("SpinWait", spinWaitWorker);
    test("Monitor", monitorWorker);
    // Barrier отдельно, т.к. требует инициализации
    cout << "Barrier время (мкс): ";
    {
        vector<thread> threads;
        barrier bar(THREAD_COUNT);
        auto start = high_resolution_clock::now(); //замеряем время

        for (int i = 0; i < THREAD_COUNT; ++i) {
            threads.emplace_back(barrierWorker, i, ref(bar));
        }

        for (auto& t : threads) {
            t.join();
        }

        auto end = high_resolution_clock::now();
        auto time = duration_cast<microseconds>(end - start);
        cout << time.count() << endl;
    }

    return 0;
}