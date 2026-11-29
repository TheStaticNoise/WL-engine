#pragma once

#include "connect.h"
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

namespace WL_engine::FFI {
    struct port {
        int write = -1; // engine write port to client
        int read = -1; // engine read port from client
        int client_read = -1; // for the client app talking to engine
        int client_write = -1; // for the client app talking to engine
        int error = 0; // has error
    };
    // creates FDs
    inline port new_port() {
        auto check = [](int fd[2]) {
          return (fd[0] > 0 && fd[1] > 0);
        };
        port new_port;
        int client_to_engine[2]={-1, -1};
        int engine_to_client[2]={-1, -1};

        pipe2(engine_to_client, O_DIRECT | O_CLOEXEC);
        pipe2(client_to_engine, O_DIRECT | O_CLOEXEC);
        if (!check(client_to_engine) || !check(engine_to_client)) {
          // fail add
          new_port.error = 1;
        }
        new_port.write = engine_to_client[1];
        new_port.client_read  = engine_to_client[0];
        new_port.client_write = client_to_engine[1];
        new_port.read  = client_to_engine[0];
        return new_port;
    }
    inline bool is_err(port& obj) {
      return obj.error != 0;
    }

    // call in child process, links IO to the port
    inline void link(port obj) {
        dup2(obj.client_write, STDOUT_FILENO); // it closes automatically!!!
        dup2(obj.client_read, STDIN_FILENO);
    }
    // call on process termination
    inline void terminate(port obj) {
        close(obj.client_read);
        close(obj.client_write);
        close(obj.read);
        close(obj.write);
        obj.client_write = -1;
        obj.client_read = -1;
        obj.read = -1;
        obj.write = -1; 
    }
}
