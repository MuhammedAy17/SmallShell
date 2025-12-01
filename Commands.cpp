#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <iostream>
#include <sched.h>
#include <vector>
#include <sstream>
#include <sys/wait.h>
#include <iomanip>
#include "Commands.h"
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

using namespace std;

#if 0
#define FUNC_ENTRY()  \
  cout << __PRETTY_FUNCTION__ << " --> " << endl;

#define FUNC_EXIT()  \
  cout << __PRETTY_FUNCTION__ << " <-- " << endl;
#else
#define FUNC_ENTRY()
#define FUNC_EXIT()
#endif

const std::string WHITESPACE = " \n\r\t\f\v";
const int MAX_NUM_OF_ARGUMENTS = 20;
const int MAX_COMMAND_LENGTH = 80;
const int MAX_JOB_LENGTH = 100;

string _ltrim(const std::string& s)
{
  size_t start = s.find_first_not_of(WHITESPACE);
  return (start == std::string::npos) ? "" : s.substr(start);
}

string _rtrim(const std::string& s)
{
  size_t end = s.find_last_not_of(WHITESPACE);
  return (end == std::string::npos) ? "" : s.substr(0, end + 1);
}

string _trim(const std::string& s)
{
  return _rtrim(_ltrim(s));
}

int _parseCommandLine(const char* cmd_line, char** args) {
  FUNC_ENTRY()
  int i = 0;
  std::istringstream iss(_trim(string(cmd_line)).c_str());
  for(std::string s; iss >> s; ) {
    args[i] = (char*)malloc(s.length()+1);
    memset(args[i], 0, s.length()+1);
    strcpy(args[i], s.c_str());
    args[++i] = NULL;
  }
  return i;

  FUNC_EXIT()
}

bool _isBackgroundComamnd(const char* cmd_line) {
  const string str(cmd_line);
  return str[str.find_last_not_of(WHITESPACE)] == '&';
}

void _removeBackgroundSign(char* cmd_line) {
  const string str(cmd_line);
  // find last character other than spaces
  unsigned int idx = str.find_last_not_of(WHITESPACE);
  // if1 all characters are spaces then return
  if (idx == string::npos) {
    return;
  }
  // if the command line does not end with & then return
  if (cmd_line[idx] != '&') {
    return;
  }
  // replace the & (background sign) with space and then remove all tailing spaces.
  cmd_line[idx] = ' ';
  // truncate the command line string up to the last non-space character
  cmd_line[str.find_last_not_of(WHITESPACE, idx) + 1] = 0;
}


// TODO: Add your implementation for classes in Commands.h 

SmallShell::SmallShell():m_currentPrompt("smash"),m_CDflag(false),m_lastDirectory(nullptr),
                        m_shellJobsList(new JobsList()),m_foreGroundPid(-1),m_currentfgCommand(""){

}

SmallShell::~SmallShell() {
    delete m_shellJobsList;
}

/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command * SmallShell::CreateCommand(const char* cmd_line) {
	// For example:
/*
  string cmd_s = _trim(string(cmd_line));
  string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

  if (firstWord.compare("pwd") == 0) {
    return new GetCurrDirCommand(cmd_line);
  }
  else if (firstWord.compare("showpid") == 0) {
    return new ShowPidCommand(cmd_line);
  }
  else if ...
  .....
  else {
    return new ExternalCommand(cmd_line);
  }
  */
    string cmd_s = _trim(string(cmd_line));
    if(cmd_s.find_first_not_of(WHITESPACE)== string::npos){
        return nullptr;
    }
    string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));
    if(cmd_s.find("|") != string::npos || cmd_s.find("|&") != string::npos){
        return new PipeCommand(cmd_line);
    }
    else if(cmd_s.find(">") != string::npos || cmd_s.find(">>") != string::npos){
        return new RedirectionCommand(cmd_line);
    }
    else if(firstWord.compare("chprompt") == 0 || firstWord.compare("chprompt&") == 0){
        return new ChpromptCommand(cmd_line);
    }
    else if(firstWord.compare("showpid") == 0 || firstWord.compare("showpid&") == 0){
        return new ShowPidCommand(cmd_line);
    }
    else if(firstWord.compare("pwd") == 0 || firstWord.compare("pwd&") == 0){
        return new GetCurrDirCommand(cmd_line);
    }
    else if(firstWord.compare("cd") == 0 || firstWord.compare("cd&") == 0){
        return new ChangeDirCommand(cmd_line,(&SmallShell::getInstance().m_lastDirectory));
    }
    else if(firstWord.compare("jobs") == 0 || firstWord.compare("jobs&") == 0){
        return new JobsCommand(cmd_line,SmallShell::getInstance().m_shellJobsList);
    }
    else if(firstWord.compare("fg") == 0 || firstWord.compare("fg&") == 0){
        return new ForegroundCommand(cmd_line,SmallShell::getInstance().m_shellJobsList);
    }
    else if(firstWord.compare("quit") == 0 || firstWord.compare("quit&") == 0){
        return new QuitCommand(cmd_line,SmallShell::getInstance().m_shellJobsList);
    }
    else if(firstWord.compare("kill") == 0 || firstWord.compare("kill&") == 0){
        return new KillCommand(cmd_line,SmallShell::getInstance().m_shellJobsList);
    }
    else if(firstWord.compare("chmod") == 0 || firstWord.compare("chmod&") == 0){
        return new ChmodCommand(cmd_line);
    }
    else{
        return new ExternalCommand(cmd_line);
    }

  return nullptr;
}

void SmallShell::executeCommand(const char *cmd_line) {
  SmallShell::getInstance().m_shellJobsList->removeFinishedJobs();
  Command * cmd = CreateCommand(cmd_line);
  if(cmd == nullptr)
      return;
  cmd->execute();
  m_foreGroundPid = -1;
  m_currentfgCommand = "";
  delete cmd;
}
//-------------------------------- Constructors-------------------------------------

Command::Command(const char *cmd_line):m_commandLine(cmd_line) {
    m_args = new char*[MAX_NUM_OF_ARGUMENTS];
    m_argsNum = _parseCommandLine(cmd_line,m_args);
    if(_isBackgroundComamnd(cmd_line))
        m_isBackground = true;
    else
        m_isBackground = false;
}

Command::~Command() {
    for (int i = 0; i <m_argsNum ; ++i) {
        if(m_args[i] != nullptr){
            delete(m_args[i]);
        }
    }
    delete [] m_args;
}

BuiltInCommand::BuiltInCommand(const char *cmd_line) : Command(cmd_line) {
    char tmp[MAX_COMMAND_LENGTH];
    strcpy(tmp,cmd_line);
    if(_isBackgroundComamnd(tmp)){
        _removeBackgroundSign(tmp);
    }
    cmd_line = tmp;
}
ExternalCommand::ExternalCommand(const char *cmd_line) : Command(cmd_line) {

}


ChangeDirCommand::ChangeDirCommand(const char *cmd_line, char **plastPwd): BuiltInCommand(cmd_line),
                                                                            m_plastPwd(plastPwd){
}


JobsList::JobEntry::JobEntry(int jobID, pid_t pid, std::string cmd):m_jobID(jobID),m_pid(pid),
                                                                m_jobCommand(cmd),is_Stopped(false) {
}


JobsList::JobsList():m_jobsList(),m_maxJobID(0) {
}

JobsCommand::JobsCommand(const char *cmd_line, JobsList *jobs) : BuiltInCommand(cmd_line),m_JobsList(jobs){

}
ForegroundCommand::ForegroundCommand(const char *cmd_line, JobsList *jobs) : BuiltInCommand(cmd_line),
                                                                             m_JobsList(jobs){
}
QuitCommand::QuitCommand(const char *cmd_line, JobsList *jobs):BuiltInCommand(cmd_line),
                                                                m_JobsList(jobs) {
}
KillCommand::KillCommand(const char *cmd_line, JobsList *jobs):BuiltInCommand(cmd_line),
                                                               m_JobsList(jobs) {

}
RedirectionCommand::RedirectionCommand(const char *cmd_line) : Command(cmd_line),m_fileDescriptor(0),
                                                                        m_standardOutput(0) {

}
ChmodCommand::ChmodCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {

}
GetCurrDirCommand::GetCurrDirCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {

}
ShowPidCommand::ShowPidCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {

}
PipeCommand::PipeCommand(const char *cmd_line) : Command(cmd_line) {
    char command[MAX_COMMAND_LENGTH];
    strcpy(command, m_commandLine.c_str());
    if(_isBackgroundComamnd(command))
        _removeBackgroundSign(command);
    int index = 0;
    m_commandLine = command;
    if(m_commandLine.find("|&") != string::npos)
    {
        index = (int)m_commandLine.find("|&");
        m_pipeType = "|&";
        m_cmd1 = m_commandLine.substr(0, index);
        m_cmd2 = m_commandLine.substr(index + 2, m_commandLine.size() - (index + 2));
        m_cmd1 = _trim(m_cmd1);
        m_cmd2 = _trim(m_cmd2);
    }
    else
    {
        index = (int)m_commandLine.find('|');
        m_pipeType = "|";
        m_cmd1 = m_commandLine.substr(0, index);
        m_cmd2 = m_commandLine.substr(index + 1, m_commandLine.size() - (index + 1));
        m_cmd1 = _trim(m_cmd1);
        m_cmd2 = _trim(m_cmd2);
    }
}


//----------------------------Job Functions----------------------------

void JobsList::addJob(Command *cmd,pid_t pid ,bool isStopped) {
    removeFinishedJobs();
    //Check Later - Might add parameter pid
    JobEntry* job=new JobEntry(m_maxJobID + 1,pid,cmd->m_commandLine);
    m_maxJobID++;
    bool flag =false;
  //  m_jobsList.push_back(job);
    for (auto it = m_jobsList.begin(); it != m_jobsList.end(); ++it) {
        if((*it)->m_jobID > job->m_jobID){
            m_jobsList.insert(it,job);
            flag =true;
        }
    }
    if(flag == false) {
        m_jobsList.push_back(job);
    }

}

void JobsList::printJobsList() {
    removeFinishedJobs();
    for(JobEntry* job:m_jobsList){
        std::cout<< (*job)<< std::endl;
    }
}

void JobsList::killAllJobs() {
    for(JobEntry* job:m_jobsList){
        if(kill(job->m_pid,SIGKILL) == -1){
            perror("smash error: kill failed");
            return;
        }
    }
}

void JobsList::removeFinishedJobs() {
    for (auto it = m_jobsList.begin(); it != m_jobsList.end(); ++it) {
        int pid_res = waitpid((*it)->m_pid,nullptr,WNOHANG);
        if(pid_res == (*it)->m_pid){
            m_jobsList.erase(it);
            --it;
        }
        if(pid_res == -1){
            perror("smash error: waitpid failed");
            return;
        }
    }
    int max = 0;
    for(JobEntry* job:m_jobsList){
        if(job->m_jobID > max)
        {
            max = job->m_jobID;
        }
    }
    m_maxJobID = max;
}

JobsList::JobEntry *JobsList::getJobById(int jobId) {
    for (JobEntry *job: m_jobsList) {
        if (job->m_jobID == jobId) {
            return job;
        }
    }
    return nullptr;
}

void JobsList::removeJobById(int jobId) {
    for (auto it = m_jobsList.begin(); it != m_jobsList.end(); ++it){
        if((*it)->m_jobID == jobId){
            m_jobsList.erase(it);
            break;
        }
    }
    int max = 0;
    for(JobEntry* job:m_jobsList){
        if(job->m_jobID > max)
        {
            max = job->m_jobID;
        }
    }
    m_maxJobID = max;
}

JobsList::JobEntry *JobsList::getLastJob(int *lastJobId) {
    if(m_jobsList.empty()) {
        return nullptr;
    }
    (*lastJobId) = m_jobsList.back()->m_jobID;
    return m_jobsList.back();
}

JobsList::JobEntry *JobsList::getLastStoppedJob(int *jobId) {
    if(!m_jobsList.empty()) {
        for (auto it = m_jobsList.rbegin(); it != m_jobsList.rend(); ++it) {
            if ((*it)->is_Stopped == true) {
                (*jobId) = (*it)->m_jobID;
                return (*it);
            }
        }
    }
    return nullptr;
}

std::ostream &operator<<(ostream &os, const JobsList::JobEntry &jobEntry) {
    os << "[" << jobEntry.m_jobID << "] " << jobEntry.m_jobCommand ;
    return os;
}

JobsList::~JobsList() {
    for(JobEntry* job:m_jobsList){
        delete job;
    }
}

//------------------------ Executes------------------------------------
void ChpromptCommand::execute() {
    if(m_argsNum == 1)
    {
        SmallShell::getInstance().setPrompt("smash");
    }
    else
    {
        SmallShell::getInstance().setPrompt(m_args[1]);
    }
}

ChpromptCommand::ChpromptCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {

}

void ShowPidCommand::execute() {
    pid_t process_id = getpid();
    std::cout << "smash pid is "<< process_id<< std::endl;
}



void GetCurrDirCommand::execute() {
    char buffer[COMMAND_ARGS_MAX_LENGTH];// Check Buffer size later
    std::cout << getcwd(buffer,sizeof(buffer))<< std::endl;

}


void ChangeDirCommand::execute() {
    if(m_argsNum >= 3){
        std::cerr << "smash error: cd: too many arguments"<< std::endl;
        return;
    }
    char *currentpath = new char[COMMAND_ARGS_MAX_LENGTH];// Check Buffer size later
    getcwd(currentpath,COMMAND_ARGS_MAX_LENGTH);
    if(m_argsNum == 2 && strcmp(m_args[1],"-") == 0){
        if(SmallShell::getInstance().m_CDflag == true) {
            if(chdir(*m_plastPwd)==-1){
                perror("smash error: chdir failed");
                return;
            }
        }
        else{
            std::cerr<<"smash error: cd: OLDPWD not set"<< std::endl;
            return;
        }
    }
    else if(m_argsNum == 2){
        if(chdir(m_args[1]) == -1){
            perror("smash error: chdir failed");
            return;
        }
        else{
            SmallShell::getInstance().m_CDflag = true;
        }
    }
    (*m_plastPwd) = currentpath;
}

void JobsCommand::execute() {
    m_JobsList->printJobsList();
}

//Check if approached a cell that is not found m_args[2] while there is no 3 arguments
void ForegroundCommand::execute() {
    m_JobsList->removeFinishedJobs();
    if(m_argsNum == 1){
        if(m_JobsList->m_jobsList.empty())
        {
            std::cerr<<"smash error: fg: jobs list is empty"<<std::endl;
            return;
        }
        int jobId;
        JobsList::JobEntry* job = m_JobsList->getLastJob(&jobId);
        std::cout << job->m_jobCommand << " " << job->m_pid << std::endl;
        SmallShell::getInstance().m_foreGroundPid = job->m_pid;
        SmallShell::getInstance().m_currentfgCommand = job->m_jobCommand;
        if(waitpid(job->m_pid,nullptr,WUNTRACED) == -1){
            perror("smash error: waitpid failed");
            return;
        }
        //Check Later: Update the shell Properties and chech WUNTRACED and check if stopped ( ctrl + z )
        m_JobsList->removeJobById(jobId);
        return;
    }

    int id = -1;
    bool stoifailed = false;
    try{
        id = stoi(m_args[1]);
    }
    catch(...){
        stoifailed = true;
    }
    JobsList::JobEntry* job = nullptr;
    if(!stoifailed){
        job = m_JobsList->getJobById(id);
        if(job == nullptr){
            std::cerr<<"smash error: fg: job-id "<< id <<" does not exist"<<std::endl;
            return;
        }
    }
    if(m_JobsList->m_jobsList.empty()&&!stoifailed)
    {
        std::cerr<<"smash error: fg: jobs list is empty"<<std::endl;
        return;
    }
    if(m_argsNum >= 3 || stoifailed){
        std::cerr<<"smash error: fg: invalid arguments"<<std::endl;
        return;
    }

    std::cout << job->m_jobCommand << " " << job->m_pid << std::endl;
    SmallShell::getInstance().m_foreGroundPid = job->m_pid;
    SmallShell::getInstance().m_currentfgCommand = job->m_jobCommand;
    if(waitpid(job->m_pid,nullptr,WUNTRACED) == -1){
        perror("smash error: waitpid failed");
        return;
    }
    m_JobsList->removeJobById(id);
    return;
}
void QuitCommand::execute() {
    m_JobsList->removeFinishedJobs();
    if(m_argsNum == 1 || strcmp(m_args[1],"kill") != 0){
        exit(0);
    }
    int size = m_JobsList->m_jobsList.size();
    std::cout<<"smash: sending SIGKILL signal to "<< size << " jobs:"<<std::endl;
    for(JobsList::JobEntry* job:m_JobsList->m_jobsList){
        std::cout<<job->m_pid<<": "<<job->m_jobCommand<<std::endl;
    }
    m_JobsList->killAllJobs();
    exit(0);
}
void KillCommand::execute() {
    m_JobsList->removeFinishedJobs();
    bool argsNumfailed = false;
    if(m_argsNum < 3){
        argsNumfailed = true;
    }
    int signal_id = 0;
    int id = 0;
    bool stoi_ID_failed = false;
    try{
        id = stoi(m_args[2]);
    }
    catch(...){
        stoi_ID_failed = true;
    }
    JobsList::JobEntry* job = nullptr;
    if(!argsNumfailed && !stoi_ID_failed){
        job = m_JobsList->getJobById(id);
        if(job == nullptr){
            std::cerr<<"smash error: kill: job-id "<< id <<" does not exist"<<std::endl;
            return;
        }
    }
    if(m_argsNum >=4)
    {
        argsNumfailed = true;
    }
    bool stoi_signalID_failed = false;
    try{
        signal_id = stoi(m_args[1]);
    }
    catch(...){
        stoi_signalID_failed = true;
    }

    if(argsNumfailed || signal_id > 0 || stoi_ID_failed || stoi_signalID_failed) {
        std::cerr<<"smash error: kill: invalid arguments"<<std::endl;
        return;
    }
    signal_id = signal_id * (-1);
    int pid = job->m_pid;
    if(kill(pid,signal_id) == -1){
        perror("smash error: kill failed");
        return;
    }
    std::cout << "signal number " << signal_id <<" was sent to pid "<<pid<< std::endl;
}
void ExternalCommand::execute() {
    char cmd_line[MAX_COMMAND_LENGTH];
    strcpy(cmd_line,m_commandLine.c_str());
    bool is_complexCommand = false;
    if(m_commandLine.find('?')!= string::npos || m_commandLine.find('*') != string::npos){
        is_complexCommand = true;
    }
    if(m_isBackground) {
        _removeBackgroundSign(cmd_line);
    }
    char* new_argv[MAX_NUM_OF_ARGUMENTS];
    _parseCommandLine(cmd_line,new_argv);
    pid_t pid = fork();
    if(pid == 0) {
        if (setpgrp() == -1) {
            perror("smash error: setpgrp failed");
            exit(EXIT_FAILURE);
        }
        if (is_complexCommand) {
            char path[10] = "/bin/bash";
            char flag[3] = "-c";
            char *args[4] = { path,flag,cmd_line, nullptr};
            if(execv(path,args) == -1) {
                perror("smash error: execvp failed");
                exit(EXIT_FAILURE);
            }
        } else {
            if (execvp(new_argv[0], new_argv) == -1) {
                perror("smash error: execvp failed");
                exit(EXIT_FAILURE);
            }
        }
        exit(0);
    }
    else{
        SmallShell& smash = SmallShell::getInstance();
        if(m_isBackground){
            ExternalCommand* command =new ExternalCommand(m_commandLine.c_str());
            smash.m_shellJobsList->addJob(command,pid);
        }
        else{
            SmallShell::getInstance().m_foreGroundPid = pid;
            SmallShell::getInstance().m_currentfgCommand = cmd_line;
            if(waitpid(pid,nullptr,WUNTRACED) == -1){
                perror("smash error: waitpid failed");
                return;
            }
        }
    }

}
void RedirectionCommand::execute() {
    prepare();
    int index;
    std::string literalCommand;
    index = m_commandLine.find(">>")!= string::npos ? (int)m_commandLine.find(">>") :(int) m_commandLine.find(">");
    literalCommand = m_commandLine.substr(0, index);
    SmallShell::getInstance().executeCommand(literalCommand.c_str());
    cleanup();

}

bool Do_dop2(int fd,int stdo)
{
    if(fd == -1) {
        if (dup2(stdo, STDOUT_FILENO) == -1) {
            perror("smash error: dup2 failed");
            return false;
        }
        perror("smash error: open failed");
        return false;
    }
    return true;
}

void RedirectionCommand::prepare() {
    m_standardOutput = dup(STDOUT_FILENO);
    if(m_standardOutput == -1){
        perror("smash error: dup failed");
        return;
    }
    if(close(STDOUT_FILENO) == -1){
        perror("smash error: close failed");
        return;
    }
    //preparing parameters for open and execute
    char command[MAX_COMMAND_LENGTH];
    strcpy(command, m_commandLine.c_str());
    if(_isBackgroundComamnd(command))
        _removeBackgroundSign(command);
    int index = 0;
    std::string type;
    std::string literalCommand;
    std::string fileName;
    if(m_commandLine.find(">>") != string::npos)
    {
        index = (int)m_commandLine.find(">>");
        type = ">>";
        literalCommand = m_commandLine.substr(0, index);
        fileName = m_commandLine.substr(index + 2, m_commandLine.size() - (index + 2));
        fileName = _trim(fileName);
    }
    else
    {
        index = (int)m_commandLine.find(">");
        type = ">";
        literalCommand = m_commandLine.substr(0, index);
        fileName = m_commandLine.substr(index + 1, m_commandLine.size() - (index + 1));
        fileName = _trim(fileName);
    }
    if(type == ">"){
        m_fileDescriptor = open(fileName.c_str(),O_WRONLY | O_CREAT | O_TRUNC,0655);
        if(!Do_dop2(m_fileDescriptor,m_standardOutput)){
            return;
        }

    }
    else if(type == ">>"){
        m_fileDescriptor = open(fileName.c_str(),O_WRONLY | O_CREAT | O_APPEND,0655);
        if(!Do_dop2(m_fileDescriptor,m_standardOutput)){
            return;
        }

    }

}

void RedirectionCommand::cleanup() {
    if(close(m_fileDescriptor) == -1){
        perror("smash error: close failed");
        return;
    }
    if(dup2(m_standardOutput,STDOUT_FILENO) == -1){
        perror("smash error: dup2 failed");
        return;
    }
    if(close(m_standardOutput) == -1){
        perror("smash error: close failed");
        return;
    }
}
void ChmodCommand::execute() {
    if(m_argsNum != 3){
        std::cerr << "smash error: chmod: invalid arguments"<<std::endl;
    }
    bool stoifailed = false;
    try{
        stoi(m_args[1]);
    }
    catch(...){
        stoifailed = true;
    }
    if(stoifailed){
        std::cerr << "smash error: chmod: invalid arguments"<<std::endl;
        return;
    }
    mode_t mode =stoi(m_args[1],nullptr,8);
    if(chmod(m_args[2],mode) == -1)
    {
        perror("smash error: chmod failed");
        return;
    }
}
void PipeCommand::execute() {
    int m_pipe[2];
    if(pipe(m_pipe)==-1)
    {
        perror("smash error: pipe failed");
        return;
    }
    pid_t pid = fork();
    if(pid == -1)
    {
        if(close(m_pipe[0]) == -1)
        {
            perror("smash error: close failed");
        }
        if(close(m_pipe[1]) == -1)
        {
            perror("smash error: close failed");
        }
        perror("smash error: fork failed");
        return;
    }
    else if (pid > 0)
    {
        //father writes
        if(close(m_pipe[0])==-1)
        {
            if(close(m_pipe[1])==-1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: close failed");
            return;
        }
        int channel = STDOUT_FILENO;
        if(m_pipeType=="|&")
        {
            channel = STDERR_FILENO;
        }
        int fd = dup(channel);
        if(fd == -1)
        {
            if(close(m_pipe[1]) == -1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: dup failed");
            return;
        }
        if(dup2(m_pipe[1],channel) == -1)
        {
            if(close(m_pipe[1]) == -1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: dup2 failed");
            return;
        }
        SmallShell::getInstance().executeCommand(m_cmd1.c_str());
        if(close(m_pipe[1])==-1)
        {
            perror("smash error: close failed");
            return;
        }
        if(close(channel)==-1)
        {
            perror("smash error: close failed");
            return;
        }
        if(dup(fd)==-1)
        {
            perror("smash error: dup failed");
            return;
        }
        if(close(fd)==-1)
        {
            perror("smash error: close failed");
            return;
        }
        waitpid(pid, nullptr,0);
    }
    else{
        if(setpgrp() == -1)
        {
            if (close(m_pipe[0]) == -1)
            {
                perror("smash error: close failed");
            }
            if (close(m_pipe[1]) == -1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: setgrp failed");
            exit(EXIT_FAILURE);
        }
        if(close(m_pipe[1])==-1)
        {
            if(close(m_pipe[0])==-1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: close failed");
            exit(EXIT_FAILURE);
        }
        if(dup2(m_pipe[0],STDIN_FILENO)==-1)
        {
            if(close(m_pipe[0])==-1)
            {
                perror("smash error: close failed");
            }
            perror("smash error: dup2 failed");
            exit(EXIT_FAILURE);
        }
        SmallShell::getInstance().executeCommand(m_cmd2.c_str());
        if(close(m_pipe[0]) == -1)
        {
            perror("smash error: close failed");
            exit(EXIT_FAILURE);
        }
        if(close(STDIN_FILENO) == -1)
        {
            perror("smash error: close failed");
            exit(EXIT_FAILURE);
        }
        exit(0);
    }

}


