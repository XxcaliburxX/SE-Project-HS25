#include <iostream>
#include "common/message.h"
#include "server/messageHandler.h"
#include "server/connectionManager.h"
#include "server/reconnectManager.h"

int main(){
    std::cout << "Hello, from Server!" << std::endl;
    MessageHandler mh;
    ReconnectManager rm(std::map<int, std::pair<long, std::string>>(), 5000);

    ConnectionManager cm(sockpp::inet_address("127.0.0.1", 12345), 5000, mh, rm);



    //simple loop to send messages to clients by id for testing.
    while (true) {
        int id;
        std::string message;
        std::string line;
        std::cout << "sending to which client: ";
        if (!std::getline(std::cin, line)) break; // EOF or error
        std::istringstream iss(line);
        if (!(iss >> id)) continue; // parse client id

        std::cout << "sending what message: ";
        if (!std::getline(std::cin, message)) break; // full message line including spaces

        bool resul = cm.send_to_client(id, Message(rummikub::common::MessageType::SERVERMESSAGE, {{"text", message}}));
        if(!resul){
            std::cout << "Failed to send message to client... maybe client doesn't exist" << id << std::endl;
        }
    }
    return 0;
}