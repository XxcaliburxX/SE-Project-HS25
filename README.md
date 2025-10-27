# Rummikub Extreme!

## Setting up the Environment on your local device:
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


Clone the gitlab repository to your folder:

```
git clone https://gitlab.inf.ethz.ch/course-secse-2025/heap-heap-hurray.git
```


## Running the Client
You can build and run the client easily using the provided RunClient.sh script. This script handles creating the build directory, compiling the client, and running it.
Usage:\
```bash RunClient.sh```


## Deadlines:

* ~SDS Submission: Friday, October 24th at 23:59 --> Final version by Wednesday Evening! (pdf by Mail to Nicolas Klose)~
* Testing Schedule: Friday, November 28th at 23:59 (pdf by Mail to Nicolas Klose)
* Full Version of Game: Sunday, December 14th at 23:59 (final git push to main branch)


## Git Must-Knows:

* Update your device with changes made to project: ```git pull```
* Add all changed files to your commit: ```git commit -a -m "<Some pretty info you wish to share with the group>"```
* Update the repository with your changes: ```git push```
