
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "IfCommand.hh"

IfCommand::IfCommand() {
    _condition = NULL;
    _listCommands =  NULL;
}


// Run condition with command "test" and return the exit value.
int
IfCommand::runTest(SimpleCommand * condition) {
    const char ** args = (const char **) malloc((condition->_arguments.size() + 2) * sizeof(char*));
    args[0] = "test";
    for(unsigned int i = 0; i < condition->_arguments.size(); i++) {
      args[i + 1] = condition->_arguments[i]->c_str();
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
    int status;
    waitpid(ret, &status, 0);
    int err = WEXITSTATUS(status);
    return err;
}

void 
IfCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
IfCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
IfCommand::clear() {
}

void 
IfCommand::print() {
    printf("IF [ \n"); 
    this->_condition->print();
    printf("   ]; then\n");
    this->_listCommands->print();
}
  
void 
IfCommand::execute() {
    // Run command if test is 0
    if (runTest(this->_condition) == 0) {
	_listCommands->execute();
    }
}

