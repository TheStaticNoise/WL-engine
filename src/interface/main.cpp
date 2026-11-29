#include <iostream>
#include <fstream>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cstring>  // for strlen
#include "../FFI/connect.h"

namespace WL_engine {
    int ENGINE_entry(int target_refresh) {
        int msFPS = 1000 / target_refresh;
        int epfd = epoll_create1(0);
        auto e = FFI::new_port();
        int pid;
        if ((pid = fork()) == 0) {
            // child
            link(e);
            execlp("python3", "python3", "test.py", NULL);
            exit(1);
        } else {
            epoll_event ev;
            ev.events = EPOLLIN;
            ev.data.fd = e.read;
            epoll_ctl(epfd, EPOLL_CTL_ADD, e.read, &ev);

            const char* msg1 = "[wl engine] ver 1.1.1\n";
            write(e.write, msg1, strlen(msg1));

            epoll_event events[10];
            int n = epoll_wait(epfd, events, 10, -1);
            if (n > 0) {
                char ee[128];
                int size = read(e.read, ee, sizeof(ee) - 1);
                if (size > 0) {
                    ee[size] = '\0';
                    std::cout << "Client: " << ee << "\n";
                }
            }

            const char* msg2 = "[wl engine] ver 1.1.2\n";
            write(e.write, msg2, strlen(msg2));

            n = epoll_wait(epfd, events, 10, -1);
            if (n > 0) {
                char ee[128];
                int size = read(e.read, ee, sizeof(ee) - 1);
                if (size > 0) {
                    ee[size] = '\0';
                    std::cout << "Client: " << ee << "\n";
                }
            }

            const char* msg3 = "<exec> print(\"GFY\")\n\0";
            write(e.write, msg3, strlen(msg3));

            n = epoll_wait(epfd, events, 10, -1);
            if (n > 0) {
                char ee[128];
                int size = read(e.read, ee, sizeof(ee) - 1);
                if (size > 0) {
                    ee[size] = '\0';
                    std::cout << "Client: " << ee << "\n";
                }
            }

            FFI::terminate(e);
            close(epfd);
            waitpid(pid, NULL, 0);
            return 0;
        }
    }
}

int main() {
    WL_engine::ENGINE_entry(60);
    return 0;
}
