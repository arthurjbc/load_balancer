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
    set<std::shared_ptr<serverVM>, compare> active_servers;
    mutex mtx;

public:
    void add(shared_ptr<serverVM> server);
    void remove(shared_ptr<serverVM> vm);
    shared_ptr<serverVM> get_VM();
};

shared_ptr<serverVM> load_balancer_ops::get_VM() {
    lock_guard<mutex> lock(mtx);

    auto it = active_servers.begin();
    auto vm = *it;

    active_servers.erase(it);
    vm->increment(); 
    active_servers.insert(vm);

    return vm;
}


void load_balancer_ops::remove(shared_ptr<serverVM> vm) {

    lock_guard<mutex> lock(mtx);
    
    auto it = active_servers.find(vm);
    if (it != active_servers.end()) {
        active_servers.erase(it);
        vm->decrement();
        active_servers.insert(vm);
    }
}

void load_balancer_ops::add(shared_ptr<serverVM> server) {
    lock_guard<std::mutex> lock(mtx);
    active_servers.insert(server);
}