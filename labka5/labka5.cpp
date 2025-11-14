#include <iostream>
#include <future>
#include <thread>
#include <chrono>
#include <syncstream>
#include <string>

using namespace std;
using namespace std::chrono;

// "Повільне" обчислення: 7 секунд
void slow(const string& name) {
    this_thread::sleep_for(7s);
    std::osyncstream(cout) << name << "\n";
}

// "Швидке" обчислення: 1 секунда
void quick(const string& name) {
    this_thread::sleep_for(1s);
    std::osyncstream(cout) << name << "\n";
}

// Функція work для варіанта №10
// Усі обчислення: A1, A2, B, C1, C2, D, F
// Повільні: A1, A2, D
// Залежності: B(A1, A2), C1(B), C2(B, D), F(D)
void work() {
    auto start = steady_clock::now();

    // --- Етап 1. Запускаємо повільні обчислення ---

    // A1 і A2 у окремих потоках через std::async
    auto fA1 = async(launch::async, [] {
        slow("A1");
        });

    auto fA2 = async(launch::async, [] {
        slow("A2");
        });

    // D виконуємо в головному потоці
    slow("D");

    // На цей момент D вже точно виконано.
    // A1, A2 також повинні завершитись приблизно одночасно з D,
    // але формально чекаємо їх через get().
    fA1.get();
    fA2.get();

    // --- Етап 2. B і F (залежать від A1, A2, D) ---

    // B залежить від A1 та A2 — вони вже завершені.
    // F залежить від D — він уже завершений.

    // Запускаємо F асинхронно, а B виконуємо в головному потоці
    auto fF = async(launch::async, [] {
        quick("F");
        });

    // B в головному потоці
    quick("B");

    // Переконуємось, що F вже завершився
    fF.get();

    // --- Етап 3. C1 та C2 (залежать від B і D) ---

    // На цьому кроці:
    // - B вже виконано
    // - D вже виконано
    // Тому можна паралельно запускати C1 і C2

    auto fC1 = async(launch::async, [] {
        quick("C1");
        });

    // C2 виконаємо в головному потоці
    quick("C2");

    // Чекаємо завершення C1
    fC1.get();

    auto end = steady_clock::now();
    auto total_seconds = duration_cast<seconds>(end - start).count();

    std::osyncstream(cout)
        << "Total time: " << total_seconds << " seconds\n"
        << "Work is done!\n";
}

int main() {
    work();
    return 0;
}