// loadgen.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <unordered_map>
#include <vector>
#include <cstdlib>   // rand, srand
#include <ctime>     // time
#include <string>

using namespace std;

static mutex logMutex;

// Generates random API events to simulate game call patterns
void generateLoad(int threadId, int eventCount) {
    // open per-thread in append mode
    ofstream fout("load_log.txt", ios::app);
    if (!fout.is_open()) {
        cerr << "Thread " << threadId << ": failed to open log file\n";
        return;
    }

    for (int i = 0; i < eventCount; ++i) {
        auto now = chrono::system_clock::now();
        time_t ts = chrono::system_clock::to_time_t(now);

        int apiId = rand() % 5; // 5 fake game APIs

        {
            lock_guard<mutex> guard(logMutex);
            fout << ts << "," << threadId << "," << apiId << "\n";
        }

        // high frequency pause
        this_thread::sleep_for(chrono::microseconds(200));
    }

    fout.close();
}

// Analyzes logs to find frequency of API calls
void analyzeLogs() {
    ifstream fin("load_log.txt");
    if (!fin.is_open()) {
        cerr << "analyzeLogs: could not open load_log.txt\n";
        return;
    }

    string line;
    unordered_map<int, long long> freq;

    while (getline(fin, line)) {
        stringstream ss(line);
        string ts, threadId, apiId;
        if (!getline(ss, ts, ',')) continue;
        if (!getline(ss, threadId, ',')) continue;
        if (!getline(ss, apiId, ',')) continue;

        try {
            int a = stoi(apiId);
            ++freq[a];
        } catch (...) {
            // ignore malformed lines
        }
    }

    cout << "\n=== API CALL FREQUENCY ===\n";
    for (auto &p : freq) {
        cout << "API " << p.first << ": " << p.second << " calls\n";
    }
}

int main() {
    // seed rand
    srand(static_cast<unsigned int>(time(nullptr)));

    int threads = 6;
    int eventsPerThread = 4000;

    vector<thread> workers;
    workers.reserve(threads);

    cout << "Starting load generation...\n";

    for (int i = 0; i < threads; ++i) {
        workers.emplace_back(generateLoad, i, eventsPerThread);
    }

    for (auto &t : workers) {
        if (t.joinable()) t.join();
    }

    cout << "Load generation complete.\n";
    analyzeLogs();

    return 0;
}
