#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <random>
#include <chrono>
#include <atomic>
#include <unistd.h>

using namespace std;

struct Brief {
    string inhalt;
    int empfaengerID;
};

const int MAX_BRIEFE=5;
atomic<int>deliveredCount(0);
mutex printMutex;

struct Empfaenger{
int id;
queue<Brief>briefkasten;
mutex briefkastenMutex;
condition_variable klingel;
bool notified= false;

};

struct Zusteller{

int id;
queue<Brief>lager;
mutex lagerMutex;
condition_variable voll;
bool bereit=true;

};

atomic<bool> running(true);




void logistikzentrum(vector<Zusteller>& zusteller, int r, int nEmpfaenger) {    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> distEmpf(0, nEmpfaenger - 1);
    uniform_int_distribution<> sleepDist(r/2, r*3/2);

    while (running) {
        this_thread::sleep_for(chrono::microseconds(sleepDist(gen)));

        Brief b;
        b.empfaengerID = distEmpf(gen);
        b.inhalt = "Hallo von LZ an Empfaenger " + to_string(b.empfaengerID);

        for (auto& z : zusteller) {
            unique_lock<mutex> lock(z.lagerMutex);
            if (z.lager.size() < MAX_BRIEFE && z.bereit) {
                z.lager.push(b);
                if (z.lager.size() == MAX_BRIEFE) {
                    z.bereit = false;
                    z.voll.notify_one();
                }
                break;
            }
        }
    }
}

void zustellerThread(Zusteller& z, vector<Empfaenger>& empfaengerListe, bool variant_b) {
    while (running) {
        unique_lock<mutex> lock(z.lagerMutex);
        z.voll.wait(lock, [&] { return !z.bereit || !running; });
if(!running) break;
        queue<Brief> zuLiefern;
        swap(z.lager, zuLiefern);
        lock.unlock();

        while (!zuLiefern.empty()) {
            Brief b = zuLiefern.front();
            zuLiefern.pop();
            this_thread::sleep_for(chrono::milliseconds(200)); // livraison

            Empfaenger& e = empfaengerListe[b.empfaengerID];
            unique_lock<mutex> elock(e.briefkastenMutex);
            e.briefkasten.push(b);
            if (variant_b) {
                e.notified = true;
                e.klingel.notify_one();
            }
        }

        z.bereit = true;
    }
}

void empfaengerThread(Empfaenger& e, bool variant_b) {
    while (running) {
        if (variant_b) {
            unique_lock<mutex> lock(e.briefkastenMutex);
            e.klingel.wait(lock, [&] { return e.notified || ! running; });
if(!running) break;
            while (!e.briefkasten.empty()) {
                Brief b = e.briefkasten.front(); e.briefkasten.pop();
                lock.unlock();
                {
                    lock_guard<mutex> l(printMutex);
                    cout << "[Empfaenger " << e.id << "] Brief: " << b.inhalt << endl;
                }
                deliveredCount++;
                lock.lock();
            }
            e.notified = false;
        } else {
            this_thread::sleep_for(chrono::milliseconds(500)); // Variante 4a polling
            unique_lock<mutex> lock(e.briefkastenMutex);
            while (!e.briefkasten.empty()) {
                Brief b = e.briefkasten.front(); e.briefkasten.pop();
                lock.unlock();
                {
                    lock_guard<mutex> l(printMutex);
                    cout << "[Empfaenger " << e.id << "] Brief: " << b.inhalt << endl;
                }
                deliveredCount++;
                lock.lock();
            }
        }
    }
}


int main(int argc, char* argv[]) {
//std::atomic<bool> running = true;
    int r = 100000, m = 10, n = 100;
    bool variant_b = true;

    if (argc >= 4) {
        r = stoi(argv[1]);
        m = stoi(argv[2]);
        n = stoi(argv[3]);
        if (argc >= 5) variant_b = (string(argv[4]) == "b");
    }

    vector<Zusteller> zusteller(m);
    vector<Empfaenger> empfaenger(n);

    for (int i = 0; i < m; ++i) zusteller[i].id = i;
    for (int i = 0; i < n; ++i) empfaenger[i].id = i;

    thread lzThread(logistikzentrum, ref(zusteller), r, n);

    vector<thread> zustellerThreads;
    for (int i = 0; i < m; ++i)
        zustellerThreads.emplace_back(zustellerThread, ref(zusteller[i]), ref(empfaenger), variant_b);

    vector<thread> empfaengerThreads;
    for (int i = 0; i < n; ++i)
        empfaengerThreads.emplace_back(empfaengerThread, ref(empfaenger[i]), variant_b);

    // Mesure du débit (simple version)
    for (int i = 0; i < 30; ++i) {
        this_thread::sleep_for(chrono::seconds(1));
        cout << "Briefe pro Sekunde: " << deliveredCount.exchange(0) << endl;
    }
running= false;

 for (auto& z : zusteller) {
        unique_lock<mutex> lock(z.lagerMutex);
        z.voll.notify_all();
    }
    for (auto& e : empfaenger) {
        unique_lock<mutex> lock(e.briefkastenMutex);
        e.klingel.notify_all();
    }
    lzThread.join();
    for (auto& t : zustellerThreads) t.join();
    for (auto& t : empfaengerThreads) t.join();


    return 0;
}
