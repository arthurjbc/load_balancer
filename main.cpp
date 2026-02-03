#include <bits/stdc++.h>
#include "proxy_tunnel.hpp"

using namespace std;

const int NUMBERSERVER = 2;

load_balancer_ops lb;

void start(tcp::acceptor& acceptor, load_balancer_ops& lb) {
    acceptor.async_accept([&acceptor, &lb](const boost::system::error_code& ec, tcp::socket socket) {
        if (!ec) {
            cout << socket.remote_endpoint() << endl;
            auto vm = lb.get_VM();

            auto session = make_shared<tunnel>(move(socket), lb);
            session->start(vm);
        }

        start(acceptor, lb);
    });
}

int main(){
    boost::asio::io_context io_ctx;
    auto vm1 = make_shared<serverVM>("Primeiro", "127.0.0.1", 9001, io_ctx);
    auto vm2 = make_shared<serverVM>("Segundo", "127.0.0.1", 9002, io_ctx);

    lb.add(vm1); lb.add(vm2);

    tcp::endpoint listen_endpoint(tcp::v4(), 8080);
    tcp::acceptor acceptor(io_ctx, listen_endpoint);

    start(acceptor, lb);

    io_ctx.run();
}