#include <iostream>
#include "server/messageHandler.h"
#include "server/connectionManager.h"

int main(){
    std::cout << "Hello, from Server!" << std::endl;
    MessageHandler mh;
    ConnectionManager cm(sockpp::inet_address("127.0.0.1", 12345), mh);

    while(true){}
    return 0;
}