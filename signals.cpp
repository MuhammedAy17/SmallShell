#include <iostream>
#include <signal.h>
#include "signals.h"
#include "Commands.h"
#include <unistd.h>
#include <sys/wait.h>

void ctrlCHandler(int sig_num) {
    std::cout<<"smash: got ctrl-C"<<std::endl;
    pid_t pid = SmallShell::getInstance().m_foreGroundPid;
    if(pid == -1)
        return;
    else{
        if(kill(pid,SIGKILL) == -1){
            perror("smash error: kill failed");
            return;
        }
        std::cout<<"smash: process "<< pid <<" was killed"<<std::endl;
        SmallShell::getInstance().m_foreGroundPid = -1;
        SmallShell::getInstance().m_currentfgCommand = "";
    }
}

void alarmHandler(int sig_num) {
  // TODO: Add your implementation
}

