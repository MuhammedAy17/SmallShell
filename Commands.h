#ifndef SMASH_COMMAND_H_
#define SMASH_COMMAND_H_

#include <vector>
#include <string.h>
#include <stack>

#define COMMAND_ARGS_MAX_LENGTH (200)
#define COMMAND_MAX_ARGS (20)

class Command {

 public:
    std::string m_commandLine;
    char **m_args;
    int m_argsNum;
    bool m_isBackground;

  Command(const char* cmd_line);
  virtual ~Command();
  virtual void execute() = 0;
  //virtual void prepare() = 0;
  //virtual void cleanup() = 0;
  // TODO: Add your extra methods if needed
};

class BuiltInCommand : public Command {
 public:
  BuiltInCommand(const char* cmd_line);
  virtual ~BuiltInCommand() {}
};

class ExternalCommand : public Command {
 public:
  ExternalCommand(const char* cmd_line);
  virtual ~ExternalCommand() {}
  void execute() override;
};

class PipeCommand : public Command {
  std::string m_cmd1;
  std::string m_cmd2;
  std::string m_pipeType;

 public:
  PipeCommand(const char* cmd_line);
  virtual ~PipeCommand() {}
  void execute() override;
};

class RedirectionCommand : public Command {
 int m_fileDescriptor;
 int m_standardOutput;
 public:
  explicit RedirectionCommand(const char* cmd_line);
  virtual ~RedirectionCommand() {}
  void execute() override;
  void prepare();// override
  void cleanup();//override
};

class ChpromptCommand : public BuiltInCommand {
public:
    ChpromptCommand(const char* cmd_line);
    virtual ~ChpromptCommand() {}
    void execute() override;
};

class ChangeDirCommand : public BuiltInCommand {
public:
    char **m_plastPwd;
  ChangeDirCommand(const char* cmd_line, char** plastPwd);
  virtual ~ChangeDirCommand() = default;
  void execute() override;
};

class GetCurrDirCommand : public BuiltInCommand {
 public:
  GetCurrDirCommand(const char* cmd_line);
  virtual ~GetCurrDirCommand() {}
  void execute() override;
};

class ShowPidCommand : public BuiltInCommand {
 public:
  ShowPidCommand(const char* cmd_line);
  virtual ~ShowPidCommand() {}
  void execute() override;
};

class JobsList;
class QuitCommand : public BuiltInCommand {
public:
    JobsList* m_JobsList;
    //----------------------------
  QuitCommand(const char* cmd_line, JobsList* jobs);
  virtual ~QuitCommand() {}
  void execute() override;
};




class JobsList {
 public:
  class JobEntry {
  public:
   int m_jobID;
   pid_t m_pid;
   std::string m_jobCommand;
   bool is_Stopped;

   friend std::ostream& operator<<(std::ostream& os, const JobEntry& jobEntry);
  public:
      JobEntry(int jobID,pid_t pid,std::string cmd);
      ~JobEntry() = default;

  };

 public:
    std::vector<JobEntry*> m_jobsList;
    int m_maxJobID;
public:
  JobsList();
  ~JobsList();
  void addJob(Command* cmd,pid_t pid, bool isStopped = false);
  void printJobsList();
  void killAllJobs();
  void removeFinishedJobs();
  JobEntry * getJobById(int jobId);
  void removeJobById(int jobId);
  JobEntry * getLastJob(int* lastJobId);
  JobEntry *getLastStoppedJob(int *jobId);
  // TODO: Add extra methods or modify exisitng ones as needed
};

class JobsCommand : public BuiltInCommand {

 public:
    JobsList* m_JobsList;
    //------------------------
  JobsCommand(const char* cmd_line, JobsList* jobs);
  virtual ~JobsCommand() {}
  void execute() override;
};

class KillCommand : public BuiltInCommand {

 public:
    JobsList* m_JobsList;
    //-------------------------------
    KillCommand(const char* cmd_line, JobsList* jobs);
    virtual ~KillCommand() {}
    void execute() override;
};

class ForegroundCommand : public BuiltInCommand {

 public:
    JobsList* m_JobsList;
    //------------------------
  ForegroundCommand(const char* cmd_line, JobsList* jobs);
  virtual ~ForegroundCommand() {}
  void execute() override;
};

class ChmodCommand : public BuiltInCommand {
 public:
  ChmodCommand(const char* cmd_line);
  virtual ~ChmodCommand() {}
  void execute() override;
};


class SmallShell {
public:
  std::string m_currentPrompt;
  bool m_CDflag;
  char *m_lastDirectory;
  JobsList* m_shellJobsList;
  pid_t m_foreGroundPid;
  std::string m_currentfgCommand;


  //---------------------------------------------
  SmallShell();//Remember to Do the Constructor ( May add some more fields )
  Command *CreateCommand(const char* cmd_line);
  SmallShell(SmallShell const&)      = delete; // disable copy ctor
  void operator=(SmallShell const&)  = delete; // disable = operator
  void setPrompt(std::string prompt){
      m_currentPrompt = prompt;
      return;
  }
  std::string getPrompt(){
      return m_currentPrompt;
  }
  static SmallShell& getInstance() // make SmallShell singleton
  {
    static SmallShell instance; // Guaranteed to be destroyed.
    // Instantiated on first use.
    return instance;
  }
  ~SmallShell();
  void executeCommand(const char* cmd_line);
};

#endif //SMASH_COMMAND_H_
