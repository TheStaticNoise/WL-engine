#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include "../../connect.h"

using namespace WL_engine::FFI;

int main() {
    auto e = new_port();
    int pid;
    if ((pid = fork()) == 0) {
        // child
        link(e);
        execlp("python3", "python3", "python.py", NULL);
        exit(1);
    } else {
        if (pid < 0) {
            return -1;
        }
        int stat = 0;
        waitpid(pid, &stat, 0);
        char ee[512];
        auto eb = read(e.read, ee, 512);
        ee[eb] = '\0';
        std::cout << "read from script: \n";
        std::cout << ee << std::endl;
        return 0;
    }
}
