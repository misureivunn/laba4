#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <random>
#include <chrono>

using namespace std;
using namespace chrono;

// Приоритет работы потоков
enum class RWPriority { ReadersFirst, WritersFirst };

// Класс, реализующий задачу читателей и писателей
class RWManager {
private:
    int id;//айди потока
    string role;

    // Общие ресурсы
    static int data;                    // Общие данные
    static mutex mtx;                    // Мьютекс для синхронизации
    static condition_variable cv;        // Уведомления потоков
    static int activeReaders;            // Читающие потоки
    static int waitingWriters;           // Ожидающие писатели
    static bool writerActive;            // Писатель пишет
    static RWPriority priority;          // Приоритет

public:
    RWManager(int id, const string& role) : id(id), role(role) {}

    static void setPriority(RWPriority p) { priority = p; } //установка приоритета

    // Метод читателя
    void read(int cycles) {
        for (int i = 0; i < cycles; ++i) {
            unique_lock<mutex> lock(mtx); //захватываем мьюьтекс
            cv.wait(lock, []() { //поток ждет, пока не выполнится условие
                if (priority == RWPriority::WritersFirst)
                    return !writerActive && waitingWriters == 0;
                return !writerActive;
            });
            activeReaders++;
            lock.unlock();

            // Чтение данных
            {
                lock_guard<mutex> outLock(mtx);
                cout << "[Читатель " << id << "] читает данные: " << data << endl;
            }
            this_thread::sleep_for(milliseconds(400)); //имитация чтения

            lock.lock();
            --activeReaders;
            if (activeReaders == 0) cv.notify_all(); //уведомление
            lock.unlock();

            this_thread::sleep_for(milliseconds(200)); //отдых 
        }
    }

    // Метод писателя
    void write(int cycles) {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dist(1, 100);

        for (int i = 0; i < cycles; ++i) {
            unique_lock<mutex> lock(mtx); //захватывает мьютекс
            ++waitingWriters;
            cv.wait(lock, []() { return activeReaders == 0 && !writerActive; }); //ждем пока нетактивных читателей и писателей
            --waitingWriters;
            writerActive = true;
            lock.unlock();

            // Запись данных
            {
                lock_guard<mutex> outLock(mtx);
                data = dist(gen); //обновляет данные
                cout << " ==> [Писатель " << id << "] обновил данные до: " << data << endl; 
            } 
            this_thread::sleep_for(milliseconds(600)); //имитация записи

            lock.lock();
            writerActive = false;
            cv.notify_all(); //уведломление ожидающих потоков
            lock.unlock(); //разблокируем мьютекс

            this_thread::sleep_for(milliseconds(300)); //отдых
        }
    }
};

// Инициализация статических полей
int RWManager::data = 0;
mutex RWManager::mtx;
condition_variable RWManager::cv;
int RWManager::activeReaders = 0;
int RWManager::waitingWriters = 0;
bool RWManager::writerActive = false;
RWPriority RWManager::priority = RWPriority::ReadersFirst;

int main() {
    setlocale(LC_ALL, "Russian");

    int choice;
    cout << "Выберите приоритет (1 - Читатели, 2 - Писатели): ";
    cin >> choice; //выбор приоритета
    RWManager::setPriority(choice == 2 ? RWPriority::WritersFirst : RWPriority::ReadersFirst);

    vector<thread> threads; //вектор потоков
    int readerCycles = 5;
    int writerCycles = 5;

    // Создаем читателей
    for (int i = 1; i <= 5; ++i)
        threads.emplace_back(&RWManager::read, RWManager(i, "Reader"), readerCycles);

    // Создаем писателей
    for (int i = 1; i <= 2; ++i)
        threads.emplace_back(&RWManager::write, RWManager(i, "Writer"), writerCycles);

    // Ждем завершения всех потоков
    for (auto& t : threads)
        t.join();

    cout << "\nВсе потоки завершили работу." << endl;
    return 0;
}