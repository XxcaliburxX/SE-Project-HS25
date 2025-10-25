#include <iostream>
#include "common/common_foo.h"
#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>
#include <thread>
#include <nlohmann/json.hpp>

sockpp::tcp_acceptor acceptor_(sockpp::inet_address(12345));
int playerCount = 42;

void handle_client(sockpp::tcp_socket sock, int playerIndex) {
    // Placeholder for client handling logic
    std::cout << "Handling client in thread: " << std::this_thread::get_id() << std::endl;
    
    // send a JSON welcome message
    nlohmann::json j;
    j["status"] = "ok";
    j["welcome_message"] = "Welcome to the server!";
    j["player_index"] = playerIndex;
    j["echo_received_data"] = true;

    std::string welcomeMsg = j.dump();
    // append newline for a simple delimiter
    welcomeMsg.push_back('\n');
    sock.write(welcomeMsg.c_str(), welcomeMsg.size());

    while(true){
        char buffer[1024];
        ssize_t bytesReceived = sock.read(buffer, sizeof(buffer));
        if (bytesReceived <= 0) {
            std::cout << "Client disconnected or error occurred." << std::endl;
            break;
        }
        // Echo back the received data
        sock.write(buffer, bytesReceived);
    }
}

void wait_for_players(){
    
    sockpp::tcp_socket sock = acceptor_.accept();
    if (!sock) {
      throw std::runtime_error("Error accepting connection: " +
                               acceptor_.last_error_str());
    }

    // Handle the new connection

    int playerIndex = playerCount++;

    std::cout << "New player connected with index: " << playerIndex << std::endl;

    // Start a thread to process actions for this client
    // Move the socket into the thread because sockpp sockets are move-only
    // pass the playerIndex into the handler so it can include it in the JSON greeting
    std::thread(handle_client, std::move(sock), playerIndex).detach();
}

int main(){
    std::cout << "Hello, from Server!" << std::endl;
    foo();
    wait_for_players();
    wait_for_players();
    return 0;
}