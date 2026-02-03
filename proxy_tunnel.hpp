#include <boost/asio.hpp>
#include <bits/stdc++.h>
#include "load_balancer.hpp"

using namespace boost::asio::ip;
using namespace std;

class tunnel : public enable_shared_from_this<tunnel> {
private:
    tcp::socket client_socket;
    tcp::socket server_socket;
    shared_ptr<serverVM> target_vm;
    load_balancer_ops& lb;
    array<char, 8162> client_to_vm_buf;
    array<char, 8162> vm_to_client_buf;

public:
    tunnel(tcp::socket socket, load_balancer_ops& lb_ops):
        client_socket(move(socket)), 
        server_socket(client_socket.get_executor()), 
        lb(lb_ops)
    {}

    ~tunnel() {
        lb.remove(target_vm); 
        cout << "Disconnected " << target_vm->name << endl;
    }

    void start(shared_ptr<serverVM> vm) {
        target_vm = vm;
        auto self = shared_from_this();

        tcp::endpoint target_endpoint(boost::asio::ip::make_address(vm->get_ip()), vm->get_port());

        server_socket.async_connect(target_endpoint, [self](const boost::system::error_code& ec) {
            if (!ec) {
                cout << "Connected " << self->target_vm->name << ' '<<  self->target_vm->rooms() << endl;
                self->pipe_client_to_vm();
                self->pipe_vm_to_client();
            } else {
                cout << ec.message() << endl;
            }
        });
    }

private:
    void pipe_client_to_vm() {
        auto self = shared_from_this();
        client_socket.async_read_some(boost::asio::buffer(client_to_vm_buf),
            [self](const boost::system::error_code& ec, std::size_t bytes) {
                if (!ec) {
                    boost::asio::async_write(self->server_socket, boost::asio::buffer(self->client_to_vm_buf, bytes),
                        [self](const boost::system::error_code& ec, std::size_t) {
                            if (!ec) self->pipe_client_to_vm();
                        });
                }
            });
    }

    void pipe_vm_to_client() {
        auto self = shared_from_this();
        server_socket.async_read_some(boost::asio::buffer(vm_to_client_buf),
            [self](const boost::system::error_code& ec, std::size_t bytes) {
                if (!ec) {
                    boost::asio::async_write(self->client_socket, boost::asio::buffer(self->vm_to_client_buf, bytes),
                        [self](const boost::system::error_code& ec, std::size_t) {
                            if (!ec) self->pipe_vm_to_client();
                        });
                }
            });
    }
};