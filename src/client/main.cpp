#include <iostream>
#include <filesystem>
#include <vector>

#include "clientApp.h"
#include "uiController.h"
#include <sockpp/tcp_connector.h>
#include <sockpp/inet_address.h>


/*
This function attempts to locate the asset directory relative to the executable path.
I (Ian) don't know what the clean way is to find out where the assets are.
Apparently some games have a launcher that sets this up but I don't know how we wanna do that.
*/
std::filesystem::path foo(int argc, char** argv){
    std::filesystem::path exePath;
    exePath = std::filesystem::absolute(argv[0]);
    std::filesystem::path exeDir = exePath.parent_path();

    // Try several likely locations relative to the executable
    std::vector<std::filesystem::path> candidates = {
        exeDir / "assets",
        exeDir.parent_path() / "assets",
        exeDir / "../assets",
        exeDir.parent_path().parent_path() / "assets",
    };

    std::filesystem::path assetPath;
    for (int i=0;i<candidates.size();i++) {
        if (std::filesystem::exists(candidates[i])) {
            assetPath = std::filesystem::canonical(candidates[i]);
            printf("Found asset at index %d: %s\n", i, assetPath.c_str());
            break;
        }
    }
    return assetPath;
}

//simple function to connect to server and say hello... TODELETE
void say_hello_to_server(){
    using namespace sockpp;
    tcp_connector conn;

    bool connected = false;
    inet_address addr("127.0.0.1", 12345);
    if (conn.connect(addr)) {
        std::cout << "Connected to server at " << addr << std::endl;
        connected = true;
    }

    if (!connected) {
        std::cerr << "Could not connect to server." << std::endl;
        return;
    }

    // Send a hello message
    const std::string msg = "HELLO_FROM_CLIENT\n";
    ssize_t sent = conn.write_n(msg.c_str(), static_cast<int>(msg.size()));
    if (sent <= 0) {
        std::cerr << "Failed to send hello to server: " << conn.last_error_str() << std::endl;
    } else {
        std::cout << "Sent hello (" << sent << " bytes) to server." << std::endl;
    }

    int received = 0;
    while(received < 2){
        char buf[512];
        ssize_t n = conn.read(buf, sizeof(buf));
        if (n > 0) {
            std::string reply(buf, buf + n);
            std::cout << "Received reply: " << reply << std::endl;
            received++;
        }
    }

    // Connector will close on destruction
}


int main(int argc, char** argv){
    std::cout << "Hello, from Client!" << std::endl;
    //say_hello_to_server(); //TODELETE
    std::filesystem::path assetPath = foo(argc, argv);

    // start main client app
    ClientApp app(assetPath.string());

    bool noSound = false;
    if(argc > 1 && std::string(argv[1]) == "-ns"){//no sound
        std::cout << "Starting client with no sound as per -ns." << std::endl;
        noSound = true;
    }

    return app.start(noSound);
}
