#include <boost/asio.hpp>
#include <bits/stdc++.h>
#include "load_balancer.hpp"

using namespace boost::asio::ip;
using namespace std;

class tunnel : public enable_shared_from_this<tunnel> {
private:
    string client_ip; 
    tcp::socket client_socket;
    tcp::socket server_socket;
    shared_ptr<serverVM> target_vm;
    load_balancer_ops& lb;
    array<char, 8162> client_buf;
    array<char, 8162> server_buf;

public:
    tunnel(tcp::socket socket, load_balancer_ops& lb_ops, string ip):
        client_socket(move(socket)), 
        server_socket(client_socket.get_executor()), 
        lb(lb_ops),
        client_ip(ip)
    {}

    ~tunnel() {
        lb.remove(target_vm);
        cout << "Disconnected " << target_vm->name << " carga: " << target_vm->rooms() <<  endl;
    }

    string get_room(string full_text){
        size_t sz = full_text.size();
        try {
            string header_param_beg = "?room=";
            size_t idx = full_text.find(header_param_beg);
            size_t beg = idx + header_param_beg.size();
            string ret;
            if (idx == string::npos) {
                return "a";
            }
            while(beg < sz && full_text[beg] == ' '){
                beg++;
            }
            
            int end = full_text.find_first_of(" \r\n", beg);
            
            if (end==string::npos){
                end = sz;
            }
            
            return full_text.substr(beg, end-beg);
        } catch (exception& e){
            return "a";
        }
    }

    void start(shared_ptr<serverVM> vm){
        target_vm = vm;
        auto self = shared_from_this();
        
        tcp::endpoint target_endpoint(boost::asio::ip::make_address(vm->get_ip()), vm->get_port());
        
        
        client_socket.async_read_some(boost::asio::buffer(client_buf),
        [self](const boost::system::error_code& ec, std::size_t bytes_transferred) {
            if (!ec) {
                self->go_route(bytes_transferred);
            }
            });
    }
    
private:
    void go_route(size_t initial_bytes){
        
        string room_name = this->get_room(client_buf.data()); 

        if (room_name == "a"){cout << "aaa" << endl; return;}
        
        target_vm = lb.get_VM(room_name); 

        auto self = shared_from_this();
        tcp::endpoint target_endpoint(boost::asio::ip::make_address(target_vm->get_ip()), target_vm->get_port());

        server_socket.async_connect(target_endpoint, 
            [self, initial_bytes](const boost::system::error_code& ec) {
                if (!ec) {
                    cout << "Connected " << self->target_vm->name << " carga: " << self->target_vm->rooms() <<  endl;
                    boost::asio::async_write(self->server_socket, boost::asio::buffer(self->client_buf, initial_bytes),
                        [self](const boost::system::error_code& ec, std::size_t) {
                            if (!ec) {
                                self->pipe_client_to_vm();
                                self->pipe_vm_to_client();
                            } else {
                                self->close_sockets();
                            }
                        });
                } else {
                    self->client_socket.close();
                }
            });
    }

    void pipe_client_to_vm() {
        auto self = shared_from_this();
        client_socket.async_read_some(boost::asio::buffer(client_buf),
            [self](const boost::system::error_code& ec, std::size_t bytes) {
                if (!ec) {
                    boost::asio::async_write(self->server_socket, boost::asio::buffer(self->client_buf, bytes),
                        [self](const boost::system::error_code& ec, std::size_t) {
                            if (!ec) self->pipe_client_to_vm();
                            else self->close_sockets();
                        });
                } else {
                    self->close_sockets();
                }
            });
    }

    void pipe_vm_to_client() {
        auto self = shared_from_this();
        server_socket.async_read_some(boost::asio::buffer(server_buf),
            [self](const boost::system::error_code& ec, std::size_t bytes) {
                if (!ec) {
                    boost::asio::async_write(self->client_socket, boost::asio::buffer(self->server_buf, bytes),
                        [self](const boost::system::error_code& ec, std::size_t) {
                            if (!ec) self->pipe_vm_to_client();
                            else self->close_sockets();
                        });
                } else {
                    self->close_sockets();
                }
            });
    }

    void close_sockets() {
        boost::system::error_code ec;
        if(client_socket.is_open()) 
            client_socket.close(ec);
        if(server_socket.is_open())
            server_socket.close(ec);
    }

};