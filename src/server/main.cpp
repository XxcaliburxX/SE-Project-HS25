#include <iostream>
#include "server/connectionManager.h"

int main(){
    std::cout << "Hello, from Server!" << std::endl;
    ConnectionManager cm(sockpp::inet_address("127.0.0.1", 12345));

    while(true){}
    return 0;
}