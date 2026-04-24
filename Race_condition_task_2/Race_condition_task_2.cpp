#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <atomic>
#include <random>

#ifdef _WIN32
#include <windows.h>
#endif

// ANSI цветовые коды
namespace Color
{
    const std::string RESET = "\033[0m";
    const std::string RED = "\033[31m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string BLUE = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN = "\033[36m";
    const std::string WHITE = "\033[37m";
    const std::string BOLD = "\033[1m";

    const std::string BG_RED = "\033[41m";
    const std::string BG_GREEN = "\033[42m";
    const std::string BG_YELLOW = "\033[43m";
    const std::string BG_BLUE = "\033[44m";
    const std::string BG_MAGENTA = "\033[45m";
    const std::string BG_CYAN = "\033[46m";
}

class ErrorSimulator
{
private:
    std::mt19937 rng;
    std::uniform_int_distribution<int> error_dist;
    std::uniform_int_distribution<int> recovery_dist;

public:
    ErrorSimulator(int error_probability = 15, int recovery_min = 100, int recovery_max = 500)
        : rng(std::random_device{}())
        , error_dist(1, 100)
        , recovery_dist(recovery_min, recovery_max) {
    }

    bool shouldThrowError()
    {
        return error_dist(rng) <= 15; // 15% вероятность
    }

    int getRecoveryTime()
    {
        return recovery_dist(rng);
    }
};

class ProgressBarManager
{
private:
    struct ThreadInfo
    {
        float progress;
        bool completed;
        double elapsed_time;
        std::thread::id thread_id;
        int error_count;
        bool in_error_state;

        ThreadInfo() : progress(0.0f), completed(false), elapsed_time(0.0),
            error_count(0), in_error_state(false) {
        }
    };

    std::mutex console_mtx;
    int num_threads;
    std::vector<ThreadInfo> thread_infos;
    std::atomic<bool> all_done{ false };
    int bar_width = 30;
    int console_start_line;

public:
    ProgressBarManager(int threads) : num_threads(threads)
    {
        thread_infos.resize(threads);

        std::cout << "=== MULTITHREADED CALCULATION ===\n" << std::endl;
        std::cout << "Threads: " << num_threads << " | Steps: 50 | Error chance: 15%\n" << std::endl;

        for (int i = 0; i < num_threads; ++i)
        {
            std::cout << "Thread " << std::setw(2) << i + 1
                << " [                              ]   0%\n";
        }

#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi);
        console_start_line = csbi.dwCursorPosition.Y - num_threads;
#else
        console_start_line = 0;
#endif
    }

    void setThreadInfo(int thread_index, std::thread::id id)
    {
        std::lock_guard<std::mutex> lock(console_mtx);
        thread_infos[thread_index].thread_id = id;
    }

    void updateProgress(int thread_index, float value, bool is_error = false)
    {
        std::lock_guard<std::mutex> lock(console_mtx);
        thread_infos[thread_index].progress = value;

        if (is_error)
        {
            thread_infos[thread_index].error_count++;
            thread_infos[thread_index].in_error_state = true;
        }

        drawBar(thread_index);

        thread_infos[thread_index].in_error_state = false;
    }

    void markCompleted(int thread_index, double elapsed_time)
    {
        std::lock_guard<std::mutex> lock(console_mtx);
        thread_infos[thread_index].completed = true;
        thread_infos[thread_index].progress = 1.0f;
        thread_infos[thread_index].elapsed_time = elapsed_time;
        drawBar(thread_index);

        bool all_completed = true;
        for (const auto& info : thread_infos)
        {
            if (!info.completed)
            {
                all_completed = false;
                break;
            }
        }
        all_done = all_completed;
    }

    bool isAllDone() const { return all_done; }

private:
    void drawBar(int thread_index)
    {
#ifdef _WIN32
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        GetConsoleScreenBufferInfo(hConsole, &csbi);
        COORD pos = { 0, (SHORT)(console_start_line + thread_index) };
        SetConsoleCursorPosition(hConsole, pos);
#else
        std::cout << "\033[" << (console_start_line + thread_index + 1) << ";1H";
#endif

        std::stringstream ss;
        const auto& info = thread_infos[thread_index];

        // Номер потока
        ss << "Thread " << std::setw(2) << (thread_index + 1) << " ";

        // Прогресс-бар — весь одного цвета в зависимости от состояния
        ss << "[";


        if (info.in_error_state)
        {
            ss << Color::BG_RED; // Красный фон при ошибке
            ss << Color::WHITE;  // Белый текст на красном фоне
        }
        else if (info.completed)
        {
            ss << Color::BG_GREEN; // Зелёный фон при завершении
        }
        else
        {
            ss << Color::BG_BLUE; // Синий фон при нормальной работе
        }

        int filled = static_cast<int>(info.progress * bar_width);
        for (int j = 0; j < bar_width; ++j)
        {
            if (j < filled)
            {
                ss << "=";
            }
            else if (j == filled && info.progress < 1.0f)
            {
                ss << ">";
            }
            else
            {
                ss << " ";
            }
        }

        ss << Color::RESET; // Сбрасываем цвет
        ss << "] ";

        // Процент
        int percent = static_cast<int>(info.progress * 100);
        ss << std::setw(3) << percent << "%";

        // Статус
        if (info.completed)
        {
            ss << Color::GREEN << " DONE" << Color::RESET;
            ss << " (" << std::fixed << std::setprecision(1) << info.elapsed_time << "s)";
            if (info.error_count > 0)
            {
                ss << Color::RED << " [" << info.error_count << " errors]" << Color::RESET;
            }
        }
        else if (info.in_error_state)
        {
            ss << Color::RED << " ERROR!" << Color::RESET;
        }
        else
        {
            ss << "      ";
        }

        std::cout << ss.str() << std::flush;

#ifdef _WIN32
        SetConsoleCursorPosition(hConsole, csbi.dwCursorPosition);
#endif
    }
};

void calculationWorker(int thread_index,
    ProgressBarManager& manager,
    int calculation_steps,
    ErrorSimulator& error_sim)
{
    manager.setThreadInfo(thread_index, std::this_thread::get_id());

    auto start_time = std::chrono::high_resolution_clock::now();

    for (int step = 0; step <= calculation_steps; ++step)
    {
        try
        {
            if (error_sim.shouldThrowError())
            {
                throw std::runtime_error("Calculation error");
            }

            // Имитация вычислений
            int workload = 10 + (thread_index % 3) * 5;
            for (volatile int i = 0; i < workload * 1000; ++i) {}

            // Нормальное обновление
            float progress = static_cast<float>(step) / calculation_steps;
            manager.updateProgress(thread_index, progress, false);

            std::this_thread::sleep_for(std::chrono::milliseconds(50 + thread_index * 10));
        }
        catch (const std::exception& e)
        {
            // Ошибка — показываем красный бар
            float progress = static_cast<float>(step) / calculation_steps;
            manager.updateProgress(thread_index, progress, true);

            // Восстановление
            int recovery = error_sim.getRecoveryTime();
            std::this_thread::sleep_for(std::chrono::milliseconds(recovery));

        }
        catch (...)
        {
            break;
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    manager.markCompleted(thread_index, elapsed.count());
}

int main()
{
    const int NUM_THREADS = 5;
    const int CALCULATION_STEPS = 50;

    ErrorSimulator error_sim;
    ProgressBarManager manager(NUM_THREADS);
    std::vector<std::thread> threads;

    for (int i = 0; i < NUM_THREADS; ++i)
    {
        threads.emplace_back(calculationWorker, i, std::ref(manager), CALCULATION_STEPS, std::ref(error_sim));
    }

    for (auto& thread : threads)
    {
        thread.join();
    }

    std::cout << "\n\n=== ALL CALCULATIONS COMPLETED ===" << std::endl;

    return EXIT_SUCCESS;
}
