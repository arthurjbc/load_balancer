#include <bits/stdc++.h>
#include <boost/asio.hpp>

using namespace std;
using namespace boost::asio::ip;

class serverVM{
private:
    string ip;
    unique_ptr<tcp::socket> socket;
    int port;
    atomic<int> active_rooms;
    
public:
    string name;
    serverVM(string server_name, string ip_adress, int port_num, boost::asio::io_context& io_ctx):
        active_rooms(0),
        name(move(server_name)),
        ip(move(ip_adress)), 
        port(port_num),
        socket(make_unique<tcp::socket>(io_ctx))
    {}

    string get_ip() const { return ip; }
    int get_port() const { return port; }
    int rooms() const { return active_rooms.load(); }
    void increment() {
        active_rooms++;
    }
    void decrement(){
        active_rooms--;
    }
};
