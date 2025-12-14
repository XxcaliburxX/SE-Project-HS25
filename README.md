# Rummikub Extreme!

This project is a C++ implementation of the game *Rummikub* and was developed as part of the *Software Engineering* Lecture at ETH Zürich.

---

## Project Structure:

* [`Docs`](Docs): Contains all Documents used in the scope of this project (i.e. SDS, SRS, Testing Schedule, Progress Slides).
* [`assets`](assets): Includes all relevant UI stuff (i.e. Sounds, Frames, Images).
* [`src`](src): Source code of the project, including the unit tests (.cpp and .hpp files).

* **Root Files**:
    * [`CMakeLists.txt`](CMakeLists.txt): Build configuration file
    * [`.gitlab-ci.yml`](.gitlab-ci.yml): GitLab CI/CD Pipeline configuration. It consists of four stages (build, test, coverage and deploy).
    * [`.gitignore`](.gitignore): Lists all files and folders to exclude from version control.
    * [`RunClient.sh`](RunClient.sh): Shell script that builds and runs a client instance.
    * [`RunServer.sh`](RunServer.sh): Shell script that builds and runs a server instance (with default values for address and port).
    * [`TestGame.sh`](TestGame.sh): Shell script that builds and launches four client instances (three muted, one unmuted) and one server instance.
    * [`run_tests.sh`](run_test.sh): Shell script that builds and runs all unit tests. It displays a short summary of the results.

---

## Setting up the Environment on your local device:

### Linux:

Clone the gitlab repository to your folder:

```
git clone https://gitlab.inf.ethz.ch/course-secse-2025/heap-heap-hurray.git
```

Any script `RunClient.sh`, `RunServer.sh` or `TestGame.sh` should build the project and execute the build.

A successful clean install was tested on a device running Arch Linux.

### Windows:

Make sure you have installed the Ubuntu Subsystem for Windows. 

The required CMake version is 3.22 or higher. You can install it by running the following commands step-by-step in the home directory (```~```):

```
sudo apt update
sudo apt install build-essential 
sudo apt install libssl-dev
export OPENSSL_ROOT_DIR=/usr/include/openssl
wget https://cmake.org/files/v3.29/cmake-3.29.2.tar.gz
tar -xzvf cmake-3.29.2.tar.gz
cd cmake-3.29.2
./bootstrap
make -j$(nproc)
sudo make install
# Update PATH Environment Variable
which cmake
/usr/local/bin/cmake
export PATH=/usr/local/bin/cmake:$PATH
source ~/.bashrc
cmake --version
```

The following packages need to be installed supplementally after the correct version of CMake has been installed:

* Udev Library: ```sudo apt install libudev-dev```
* Vorbis: ```sudo apt-get install libvorbis-dev```
* FLAC: ```sudo apt install libsndfile1-dev```
* X11: ```sudo apt install xorg libx11-dev```


Clone the gitlab repository to your folder:

```
git clone https://gitlab.inf.ethz.ch/course-secse-2025/heap-heap-hurray.git
```

---

## Running the Client
You can build and run the client easily using the provided RunClient.sh script. This script handles creating the build directory, compiling the client, and running it.

Usage:\
```bash RunClient.sh```

---

## Running the Server
You can build and run a server instance easily using the provided RunServer.sh script. This script is very similar to RunClient.sh and it handles creating the build directory (if none exists), compiling the server and starting it. As a default, the script selects:
* the server address `127.0.0.1`
* the server port `12345`

Usage:\
```bash RunServer.sh```

---

## Running Test Cases

To execute all testing suites, one may call the run_tests.sh script. This script handles creating the build directory (if none exists), running cmake, building and running the tests and calculating/displaying the statistics.

Usage:\
```bash run_tests.sh```

---

## During the Game:

### Reconnections

If a client crashes, on e may create a new client instance and connect to the lobby using the same credentials (meaning server address, port and username) to rejoin the game.