#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

int main() {
    int en_to_sc[2];
    int sc_to_en[2];
    pipe2(en_to_sc, O_DIRECT | O_CLOEXEC);
    pipe2(sc_to_en, O_DIRECT | O_CLOEXEC);

    int write_to_script = en_to_sc[1];
    int rd_from_engine  = en_to_sc[0];
    int write_to_engine = sc_to_en[1];
    int rd_from_script  = sc_to_en[0];
    int pid;
    if ((pid = fork()) == 0) {
        // child
        dup2(write_to_engine, STDOUT_FILENO); // it closes automatically!!!
        dup2(rd_from_engine, STDIN_FILENO);
        execlp("python3", "python3", "python.py", NULL);
        exit(1);
    } else {
        int stat = 0;
        waitpid(pid, &stat, 0);
        char ee[512];
        auto e = read(rd_from_script, ee, 512);
        ee[e] = '\0';
        std::cout << "read from script: \n";
        std::cout << ee << std::endl;
        return 0;
    }
}
