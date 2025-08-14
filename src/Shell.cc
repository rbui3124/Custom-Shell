
#include <unistd.h>
#include <cstdio>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>

#include "Command.hh"
#include "Shell.hh"
#include "y.tab.hh"

int yyparse(void);
void yyrestart(FILE * file);

Shell * Shell::TheShell;
char * path;

Shell::Shell() {
    this->_level = 0;
    this->_enablePrompt = true;
    this->_listCommands = new ListCommands(); 
    this->_simpleCommand = new SimpleCommand();
    this->_pipeCommand = new PipeCommand();
    this->_currentCommand = this->_pipeCommand;
    if ( !isatty(0)) {
	this->_enablePrompt = false;
    }
}

void Shell::prompt() {
    if (_enablePrompt) {
  if(getenv("PROMPT") != NULL) {
    printf("\r%s ", getenv("PROMPT"));
  }
  else {
	  printf("\rmyshell> ");
  }
	fflush(stdout);
    }
}

void Shell::print() {
    printf("\n--------------- Command Table ---------------\n");
    this->_listCommands->print();
}

void Shell::clear() {
    this->_listCommands->clear();
    this->_simpleCommand->clear();
    this->_pipeCommand->clear();
    this->_currentCommand->clear();
    this->_level = 0;
}

void Shell::execute() {
  if (this->_level == 0 ) {
   // this->print();
    this->_listCommands->execute();
    this->_listCommands->clear();
    this->prompt();
  }
}

void yyset_in (FILE *  in_str );
extern "C" void disp(int)
{
  printf("\n");
  Shell::TheShell->prompt();
}

extern "C" void killz(int)
{
  while(waitpid(-1, NULL, WNOHANG) > 0){
  }
}

int 
main(int argc, char **argv) {
  char * input_file = NULL;
  if ( argc > 1 ) {
    input_file = argv[1];
    FILE * f = fopen(input_file, "r");
    if (f==NULL) {
	fprintf(stderr, "Cannot open file %s\n", input_file);
        perror("fopen");
        exit(1);
    }
    yyset_in(f);
  }

  path = argv[0];
  char pathBuf[256];
  setenv("SHELL", realpath(path, pathBuf), 1);
  size_t numArg = argc - 2;
  setenv("#", (char *) std::to_string(numArg).c_str(), 1);
  for(int i = 0; i < argc - 1; i++) {
    setenv((char *) std::to_string(i).c_str(), argv[i + 1], 1);
  }
  Shell::TheShell = new Shell();
  struct sigaction sa;
  sa.sa_handler = disp;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;
  if(sigaction(SIGINT, &sa, NULL)){
    perror("sigaction");
    exit(2);
  }
  struct sigaction siga;
  siga.sa_handler = killz;
  sigemptyset(&siga.sa_mask);
  siga.sa_flags = SA_RESTART;
  if(sigaction(SIGCHLD, &siga, NULL)){
    perror("sigaction");
    exit(-2);
  }
  
 // FILE * rc = fopen(".shellrc", "r");
  /*
  if(!rc) {
  }
  else{
    yyset_in(rc);
    Shell::TheShell->_enablePrompt = false;
    yyrestart(rc);
    yyparse();
    yyrestart(stdin);
    fclose(rc);
    Shell::TheShell->_enablePrompt = true;
  }
  */
  if (input_file != NULL) {
    // No prompt if running a script
    Shell::TheShell->_enablePrompt = false;
  }
  else {
    Shell::TheShell->prompt();
  }
  yyparse();
}


