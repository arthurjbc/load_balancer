#include <bits/stdc++.h>
#include "server.hpp"

using namespace std;

struct compare{
    bool operator()(const shared_ptr<serverVM>& a, const shared_ptr<serverVM>& b) const {
        if (a->rooms() != b->rooms()) {
            return a->rooms() < b->rooms();
        }
        return a.get() < b.get();
    }
};

class load_balancer_ops {

private:
    vector<shared_ptr<serverVM>> active_servers;
    map<string, shared_ptr<serverVM>> hash_rooms;
    mutex mtx;

public:
    void add(shared_ptr<serverVM> server);
    void remove(shared_ptr<serverVM> vm);
    shared_ptr<serverVM> get_VM(string room);
};

shared_ptr<serverVM> load_balancer_ops::get_VM(string room) {
    lock_guard<mutex> lock(mtx);

    shared_ptr<serverVM> vm = nullptr;

    auto it = hash_rooms.find(room);
        if (it != hash_rooms.end()) {
            vm = it->second;
        } else {
            auto min_it = min_element(active_servers.begin(), active_servers.end(),
                [](const shared_ptr<serverVM>& a, const shared_ptr<serverVM>& b) {
                    return a->rooms() < b->rooms();
                });
            
            vm = *min_it;
            
            if (!room.empty()) {
                hash_rooms[room] = vm;
            }
        }

        vm->increment();
        auto vm1 = active_servers[0];
        auto vm2 = active_servers[1];
        cout << endl << vm2->name << ": " << vm2->rooms() << " | " << vm1->name << ": " << vm1->rooms() << endl;

        return vm;
}


void load_balancer_ops::remove(shared_ptr<serverVM> vm) {
    lock_guard<mutex> lock(mtx);
    auto vm1 = active_servers[0];
    auto vm2 = active_servers[1];
    if (vm) vm->decrement();
    cout << endl << vm2->name << ": " << vm2->rooms() << " | " << vm1->name << ": " << vm1->rooms() << endl;
}

void load_balancer_ops::add(shared_ptr<serverVM> server) {
    lock_guard<std::mutex> lock(mtx);
    active_servers.push_back(server);
}