#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>


enum class MemoryOrder {
    RELAXED,        // memory_order_relaxed
    ACQUIRE_RELEASE, // memory_order_acquire / memory_order_release
    SEQ_CST         // memory_order_seq_cst 
};

class BankQueue
{
private:
    std::atomic<int> clients_count;
    int max_clients;
    std::mutex mtx;  
    std::atomic<bool> clients_done{ false };
    MemoryOrder order_type;

public:
    BankQueue(int max, MemoryOrder order = MemoryOrder::SEQ_CST) : clients_count(0), max_clients(max), order_type(order) 
    {}

    bool addClient()
    {
        std::lock_guard<std::mutex> lock(mtx);
      
        int current = clients_count.load(getLoadOrder());

        if (current < max_clients)
        {
            clients_count.store(current + 1, getStoreOrder());
            std::cout << "[Client] New Client. " << (current + 1)
                << " in queue (order: " << getOrderTypeName() << ")" << std::endl;
            return true;
        }
        else
        {
            std::cout << "[Client] Queue is full! Maximum: "
                << max_clients << std::endl;
            return false;
        }
    }

    bool serveClient()
    {
        std::lock_guard<std::mutex> lock(mtx);

        int current = clients_count.load(getLoadOrder());

        if (current > 0)
        {
            clients_count.store(current - 1, getStoreOrder());
            std::cout << "[Operator] Client served. In queue: "
                << (current - 1)
                << " (order: " << getOrderTypeName() << ")" << std::endl;
            return true;
        }
        else
        {
            std::cout << "[Operator] Queue empty, client awaited..." << std::endl;
            return false;
        }
    }

    int getCount()
    {
        return clients_count.load(getLoadOrder());
    }

    void setClientsDone()
    {
        clients_done.store(true, getStoreOrder());
    }

    bool isClientsDone()
    {
        return clients_done.load(getLoadOrder());
    }

    std::string getOrderTypeName() const
    {
        switch (order_type)
        {
        case MemoryOrder::RELAXED: return "relaxed";
        case MemoryOrder::ACQUIRE_RELEASE: return "acquire/release";
        case MemoryOrder::SEQ_CST: return "seq_cst";
        default: return "unknown";
        }
    }

private:
    std::memory_order getLoadOrder() const
    {
        switch (order_type)
        {
        case MemoryOrder::RELAXED: return std::memory_order_relaxed;
        case MemoryOrder::ACQUIRE_RELEASE: return std::memory_order_acquire;
        case MemoryOrder::SEQ_CST: return std::memory_order_seq_cst;
        default: return std::memory_order_seq_cst;
        }
    }

    std::memory_order getStoreOrder() const
    {
        switch (order_type)
        {
        case MemoryOrder::RELAXED: return std::memory_order_relaxed;
        case MemoryOrder::ACQUIRE_RELEASE: return std::memory_order_release;
        case MemoryOrder::SEQ_CST: return std::memory_order_seq_cst;
        default: return std::memory_order_seq_cst;
        }
    }
};

void clientFunction(BankQueue& queue, int total_clients)
{
    int clients_added = 0;

    while (clients_added < total_clients)
    {
        if (queue.addClient())
        {
            ++clients_added;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    queue.setClientsDone();
    std::cout << "[Client] All clients arrived, terminating service" << std::endl;
}

void operatorFunction(BankQueue& queue)
{
    while (true)
    {
        if (queue.getCount() > 0)
        {
            queue.serveClient();
        }
        else if (queue.isClientsDone())
        {
            std::cout << "[Operator] Working day is over, leaving home!" << std::endl;
            break;
        }

        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}

void runSimulation(int max_clients, int total_clients, MemoryOrder order)
{
    BankQueue queue(max_clients, order);

    std::cout << "\n=== Testing with memory_order_" << queue.getOrderTypeName() << " ===" << std::endl;
    std::cout << "Maximum in queue: " << max_clients << std::endl;
    std::cout << "Total amount of clients: " << total_clients << std::endl;
    std::cout << "Client arriving each 1 second" << std::endl;
    std::cout << "Operator working in 2 seconds\n" << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::thread client(clientFunction, std::ref(queue), total_clients);
    std::thread operator_(operatorFunction, std::ref(queue));

    client.join();
    operator_.join();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "\n=== Simulation completed in " << duration.count() << "ms ===" << std::endl;
    std::cout << "Final queue count: " << queue.getCount() << " clients\n" << std::endl;
}

int main(int argc, char** argv)
{
    int max_clients, total_clients;

    std::cout << "Enter maximum clients in queue: ";
    std::cin >> max_clients;
    std::cout << "Enter entire amount of clients arriving: ";
    std::cin >> total_clients;

    if (max_clients <= 0 || total_clients <= 0)
    {
        std::cout << "Positive numbers only!" << std::endl;
        return 1;
    }

    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "TESTING DIFFERENT MEMORY ORDERING MODES" << std::endl;
    std::cout << std::string(60, '=') << std::endl;

    runSimulation(max_clients, total_clients, MemoryOrder::RELAXED);

    std::cout << std::string(60, '-') << std::endl;
    runSimulation(max_clients, total_clients, MemoryOrder::ACQUIRE_RELEASE);

    std::cout << std::string(60, '-') << std::endl;
    runSimulation(max_clients, total_clients, MemoryOrder::SEQ_CST);

    std::cout << std::string(60, '=') << std::endl;
    std::cout << "All simulations completed successfully!" << std::endl;
    std::cout << std::string(60, '=') << std::endl;

    return EXIT_SUCCESS;
}