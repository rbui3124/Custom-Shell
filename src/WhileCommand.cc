#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <cstdlib>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "WhileCommand.hh"

WhileCommand::WhileCommand() {
    _condition = NULL;
    _listCommands =  NULL;
}


// Run condition with command "test" and return the exit value.
int
WhileCommand::runTest(SimpleCommand * condition) {
    const char ** args = (const char **) malloc((condition->_arguments.size() + 2) * sizeof(char*));
    args[0] = "test";
    int tmpout = dup(1);
    for(unsigned int i = 0; i < condition->_arguments.size(); i++) {
      std::string comm = condition->_arguments[i]->c_str();
      size_t startB = comm.find("{");
      size_t endB = 0;
      if(startB != std::string::npos) {
        endB = comm.find("}", startB);
        std::string envVal = comm.substr(startB + 1, endB - startB - 1);
        std::string repComm;
        repComm = getenv(envVal.c_str());
        comm.replace(startB - 1, endB - startB + 2, repComm);
        std::string * newStr = (std::string *) new std::string(comm);
        args[i + 1] = newStr->c_str();
      }
      else {
        args[i + 1] = condition->_arguments[i]->c_str();
      }
      if(i + 2 == condition->_arguments.size()) {
        args[i + 2] = NULL;
      }
    }
    int pout[2];
    pipe(pout);

    int ret = fork();
    if (ret == 0) {
      dup2(pout[1], 1);
      execvp(args[0], (char * const *) args);
      exit(1);
    }
    else if (ret < 0) {
      perror("fork");
      exit(1);
    }
    close(pout[1]);
    dup2(tmpout, 1);
    close(tmpout);
    int status;
    waitpid(ret, &status, 0);
    int err = WEXITSTATUS(status);
    return err;
}

void 
WhileCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
WhileCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
WhileCommand::clear() {
}

void 
WhileCommand::print() {
    printf("WHILE [ \n"); 
    this->_condition->print();
    printf("   ]; do\n");
    this->_listCommands->print();
}
  
void 
WhileCommand::execute() {
    // Run command if test is 0
    while (runTest(this->_condition) == 0) {
	_listCommands->execute();
    }
}

