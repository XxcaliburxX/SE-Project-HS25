#include <iostream>
#include <filesystem>
#include <vector>

#include "clientApp.h"
#include "uiController.h"
#include <sockpp/tcp_connector.h>
#include <sockpp/inet_address.h>
/**
* @file main.cpp
* @brief Entry point for the Rummikub client application
*/

/*
This function attempts to locate the asset directory relative to the executable path.
I (Ian) don't know what the clean way is to find out where the assets are.
Apparently some games have a launcher that sets this up but I don't know how we wanna do that.
*/

/**
* @brief Locates the asset directory based on the executable path.
* @param argc Argument count from main
* @param argv Argument vector from main
* @return The path to the asset directory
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

/**
* @brief Main entry point for the Rummikub client application.
* @param argc Argument count
* @param argv Argument vector
* @return Exit code
*/
int main(int argc, char** argv){
    std::cout << "Hello, from Client!" << std::endl;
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
