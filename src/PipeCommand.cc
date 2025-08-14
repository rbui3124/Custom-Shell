
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <pwd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <functional>

#include "PipeCommand.hh"
#include "Shell.hh"


PipeCommand::PipeCommand() {
    // Initialize a new vector of Simple PipeCommands
    _simpleCommands = std::vector<SimpleCommand *>();

    _outFile = NULL;
    _inFile = NULL;
    _errFile = NULL;
    _append = false;
    _background = false;
    _redir = 0;
}

void PipeCommand::insertSimpleCommand( SimpleCommand * simplePipeCommand ) {
    // add the simple command to the vector
    _simpleCommands.push_back(simplePipeCommand);
}

void PipeCommand::clear() {
    return;
    // deallocate all the simple commands in the command vector
    for (auto simplePipeCommand : _simpleCommands) {
        delete simplePipeCommand;
    }
    // remove all references to the simple commands we've deallocated
    // (basically just sets the size to 0)
    _simpleCommands.clear();

    if ( _outFile ) {
        delete _outFile;
    }
    _outFile = NULL;

    if ( _inFile ) {
        delete _inFile;
    }
    _inFile = NULL;

    if ( _errFile ) {
        delete _errFile;
    }
    _errFile = NULL;

    _background = false;

    _append = false;
}
void PipeCommand::print() {
    printf("\n\n");
    //printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple PipeCommands\n");
    printf("  --- ----------------------------------------------------------\n");

    int i = 0;
    // iterate over the simple commands and print them nicely
    for ( auto & simplePipeCommand : _simpleCommands ) {
        printf("  %-3d ", i++ );
        simplePipeCommand->print();
    }

    printf( "\n\n" );
    printf( "  Output       Input        Error        Background\n" );
    printf( "  ------------ ------------ ------------ ------------\n" );
    printf( "  %-12s %-12s %-12s %-12s\n",
            _outFile?_outFile->c_str():"default",
            _inFile?_inFile->c_str():"default",
            _errFile?_errFile->c_str():"default",
            _background?"YES":"NO");
    printf( "\n\n" );
}

bool myStrCmp(const std::string * str1, const std::string * str2) {
  return *str1 < *str2;
}

void expandWildcard(std::vector<std::string *> * ptr, const char * prefix, const char * suffix) {
  std::string newSuf = std::string(suffix);
  std::string newPre;
  if(suffix[0] == 0) {
    if(prefix[0] != '/') {
      ptr->push_back((std::string *) new std::string(prefix));
      return;
    }
    ptr->push_back((std::string *) new std::string(prefix + 1));
    return;
  }
  if((newSuf.find("*") == std::string::npos) && (newSuf.find("?") == std::string::npos)) {
    ptr->push_back((std::string *) new std::string(suffix));
    return;
  }
  newPre = std::string(prefix);
  size_t ind = newSuf.find('/');
  char * sl = strchr( (char *) suffix, '/');
  std::string component;
  std::string fill;
  if(ind != std::string::npos) {
    component = newSuf.substr(0, ind);
    suffix = sl + 1;
    newSuf = std::string(suffix);
  }
  else {
    component = newSuf;
    suffix = suffix + strlen(suffix);
    newSuf = std::string(suffix);
  }
  if((component.find("*") == std::string::npos) && (component.find("?") == std::string::npos)) {
    newPre = newPre + "/" + component;
    expandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
    return;
  }
  std::string reg = "^";

  for (char c : component) {
    if(c == '*') {
      reg += ".*";
    }
    else if(c == '?') {
      reg += "?";
    }
    else if(c == '.') {
      reg += "\\.";
    }
    else {
      reg += c;
    }
  }
  reg += "$";

  std::regex regex(reg);
  DIR * dir;
  if(prefix[0] == 0) {
    dir = opendir(".");
  }
  else {
    char * newDir = strdup(prefix);
    while(newDir[1] == '/') {
      newDir++;
    }
    dir = opendir(newDir);
  }
  if (dir == NULL) {
   return;
  }
  struct dirent * ent;
  while ((ent = readdir(dir)) != NULL) {
    if(std::regex_match(ent->d_name, regex)) {
      if(ent->d_name[0] == '.') {
        if(component[0] == '.') {
          if(std::string(prefix) == "") {
            newPre = ent->d_name;
          }
          else {
            newPre = std::string(prefix) + "/" + ent->d_name;
          }
          expandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
        }
      }
      else {
        if(std::string(prefix) == "") {
          newPre = ent->d_name;
        }
        else {
          newPre = std::string(prefix) + "/" + ent->d_name;
        }
        expandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
      }
    }
  }
  closedir(dir);
}

void sortVec(const char * arg,  std::vector<std::string *> * ptr) {
  std::vector<std::string *> wildVec;
  std::vector<std::string *> * wildPtr = &wildVec;
  std::string newArg = std::string(arg);
  expandWildcard(wildPtr, "", arg);
  std::sort(wildVec.begin(), wildVec.end(), myStrCmp);
  if(wildPtr->size() == 0) {
    ptr->push_back((std::string *) new std::string(arg));
  }
  for(unsigned int i = 0; i < wildVec.size(); i++) {
    ptr->push_back(wildVec[i]);
  }
  return;
}
void PipeCommand::execute() {
    // Don't do anything if there are no simple commands
    if ( _simpleCommands.size() == 0 ) {
        Shell::TheShell->prompt();
        return;
    }
    extern int yylex_destroy();
    if(!strcmp(_simpleCommands[0]->_arguments[0]->c_str(), "exit")) {
      if(_simpleCommands[0]->_arguments.size() == 2){
        if(!strcmp(_simpleCommands[0]->_arguments[1]->c_str(), "-m")) {
          yylex_destroy();
          delete Shell::TheShell;
          exit(1);
        }
      }
      printf("Good bye!!\n");
      yylex_destroy();
      delete Shell::TheShell;
      exit(1);
    }
    if(!strcmp(_simpleCommands[0]->_arguments[0]->c_str(), "unsetenv")) {
      if(_simpleCommands[0]->_arguments.size() == 2) {
        unsetenv(_simpleCommands[0]->_arguments[1]->c_str());
        clear();
        return;
      }
    }
    if(!strcmp(_simpleCommands[0]->_arguments[0]->c_str(), "cd")) {
      if(_simpleCommands[0]->_arguments.size() == 1) {
        chdir(getenv("HOME"));
      }
      else {
        std::string checkDir = _simpleCommands[0]->_arguments[1]->c_str();
        size_t startB = checkDir.find("{");
        size_t endB = 0;
        while(startB != std::string::npos) {
          endB = checkDir.find("}", startB);
          std::string envVal = checkDir.substr(startB + 1, endB - startB - 1);
          std::string repComm = getenv(envVal.c_str());
          checkDir.replace(startB - 1, endB - startB + 2, repComm);
          startB = checkDir.find("{");
        }
        int res = chdir(checkDir.c_str());
        if(res == -1) {
          fprintf(stderr, "cd: can't cd to %s", checkDir.c_str());
        }
      }
      return;
    }
    // Print contents of PipeCommand data structure
    //if (isatty(0)) {
    //  print();
    // }
    // Add execution here
    // For every simple command fork a new process
    // Setup i/o redirection
    // and call exec
    std::string procid = std::to_string(getpid());
    setenv("$", procid.c_str(), 1);
    int ret;
    int tmpin = dup(0);
    int tmpout = dup(1);
    int tmperr = dup(2);
    int fdin;
    if(_inFile) {
      const char * inputFile = _inFile->c_str();
      fdin = open(inputFile, O_RDONLY);
    }
    else {
      fdin = dup(tmpin);
    }
    int fdout;
    int fderr;
    for (unsigned long i = 0; i < _simpleCommands.size(); i++) {
      SimpleCommand * s = _simpleCommands[i];
      std::vector<std::string *> subVec;
      std::vector<std::string *> * ptr = &subVec;
      for(unsigned long j = 0; j < s->_arguments.size(); j++) {
        std::string newComm = s->_arguments[j]->c_str();
        if(((newComm.find("$") != std::string::npos) && (newComm.find("(") != std::string::npos)) || newComm.find("`") != std::string::npos) {
          std::string subComm = newComm;
          if((newComm.find("$") != std::string::npos) && (newComm.find("(") != std::string::npos)) {
            size_t startP = newComm.find("(");
            size_t endP = newComm.find(")");
            subComm = newComm.substr(startP + 1, endP - startP - 1);
          }
          else {
            size_t startQ = newComm.find("`");
            size_t endQ = newComm.find("`", startQ + 1);
            subComm = newComm.substr(startQ + 1, endQ - startQ - 1);
          }
          int pin[2];
          int pout[2];
          pipe(pin);
          pipe(pout);
          int subFork = fork();
          if(subFork == 0) {
            close(pin[1]);
            close(pout[0]);
            dup2(pin[0], 0);
            dup2(pout[1], 1);
            execlp("/proc/self/exe", "/proc/self/exe", NULL);
            perror("execlp");
            exit(1);
          }
          else if(subFork > 0) {
            write(pin[1], subComm.c_str(), subComm.length());
            write(pin[1], "\n", 1);
            write(pin[1], "exit -m\n", 8);
            close(pin[1]);
            waitpid(ret, NULL, 0);
            close(pin[0]);
            close(pout[1]);
            char c;
            char * outBuf = new char[4096];
            int bufIt = 0;
            while(read(pout[0], &c, 1)) {
              if(c == '\n') {
                outBuf[bufIt] = ' ';
                bufIt++;
              }
              else {
                outBuf[bufIt] = c;
                bufIt++;
              }
            }
            close(pout[0]);
            outBuf[bufIt] = '\0';
            std::string outWord;
            std::istringstream iss(outBuf);
            while(std::getline(iss, outWord, ' ')) {
              subVec.push_back((std::string *) new std::string(outWord));
            }
          }
          else {
            perror("fork");
            return;
          }
        }
        else {
        size_t startB = newComm.find("{");
        size_t endB = 0;
        while(startB != std::string::npos) {
          endB = newComm.find("}", startB);
          std::string envVal = newComm.substr(startB + 1, endB - startB - 1);
          std::string repComm;
          if(!strcmp(envVal.c_str(), "_")) {
            repComm = getenv("_lastarg");
          }
          else {
            repComm = getenv(envVal.c_str());
          }
          newComm.replace(startB - 1, endB - startB + 2, repComm);
          startB = newComm.find("{");
        }
          sortVec(newComm.c_str(), ptr);
        }
      }
      dup2(fdin, 0);
      close(fdin);
      if(i == _simpleCommands.size() - 1) {
        if(_outFile) {
          if(_append) {
            const char * outputFile = _outFile->c_str();
            fdout = open(outputFile, O_APPEND|O_WRONLY|O_CREAT, 0666);
          }
          else {
            const char * outputFile = _outFile->c_str();
            fdout = open(outputFile, O_TRUNC|O_WRONLY|O_CREAT, 0666);
          }
        }
        else {
          fdout = dup(tmpout);
        }
        if(_errFile) {
          if(_append) {
            const char * errFile = _errFile->c_str();
            fderr = open(errFile, O_APPEND|O_WRONLY|O_CREAT, 0666);
          }
          else {
            const char * errFile = _errFile->c_str();
            fderr = open(errFile, O_TRUNC|O_WRONLY|O_CREAT, 0666);
          }
        }
        else {
          fderr = dup(tmperr);
        }
        dup2(fderr, 2);
        close(fderr);
      }
      else {
        int fdpipe[2];
        pipe(fdpipe);
        fdout = fdpipe[1];
        fdin = fdpipe[0];
      }
      dup2(fdout, 1);
      close(fdout);
      if(!strcmp(subVec[0]->c_str(), "setenv")) {
        if(subVec.size() == 3) {
          if(getenv(subVec[1]->c_str()) == NULL) {
            setenv(subVec[1]->c_str(), subVec[2]->c_str(), 0);
          }
          else {
            setenv(subVec[1]->c_str(), subVec[2]->c_str(), 1);
          }
        }
        clear();
        return;
      }
      ret=fork();
      if(ret == 0) {
        SimpleCommand * s = _simpleCommands[i];
        if(!strcmp(s->_arguments[0]->c_str(), "printenv")) {
          char ** p = environ;
          while(*p != NULL) {
            printf("%s\n", *p);
            p++;
          }
          exit(0);
        }
        const char ** args = (const char **)
             malloc((subVec.size() + 1) * sizeof(char*));
        for(unsigned int l = 0; l < subVec.size(); l++) {
          args[l] = subVec[l]->c_str();
        }
        args[subVec.size()] = NULL;
        execvp(args[0], (char* const*) args);
        perror("execvp");
        exit(1);
      }
      else if (ret < 0) {
        perror("fork");
        return;
      }
      setenv("_lastarg", (char *) _simpleCommands[i]->_arguments[_simpleCommands[i]->_arguments.size() - 1]->c_str(), 1);
    }
    dup2(tmpin, 0);
    dup2(tmpout, 1);
    dup2(tmperr, 2);
    close(tmpin);
    close(tmpout);
    close(tmperr);
    if(!_background) {
      int status;
      waitpid(ret, &status, 0);
      if(WIFEXITED(status)) {
        std::string envVal = std::to_string(WEXITSTATUS(status));
        if(getenv("?") == NULL) {
          setenv("?", envVal.c_str(), 0);
        }
        else {
          setenv("?", envVal.c_str(), 1);
        }
        if(WIFEXITED(status) != 0) {
          if(getenv("ON_ERROR") != NULL) {
            printf("%s\n", getenv("ON_ERROR"));
          }
        }
      }
    }
    else {
      std::string envVal = std::to_string(ret);
      if(getenv("!") == NULL) {
        setenv("!", envVal.c_str(), 0);
      }
      else {
        setenv("!", envVal.c_str(), 1);
      }
    }
    // Clear to prepare for next command
    clear();
    // Print new prompt
    Shell::TheShell->prompt();
}

// Expands environment vars and wildcards of a SimpleCommand and
// returns the arguments to pass to execvp.
char ** 
PipeCommand::expandEnvVarsAndWildcards(SimpleCommand * simpleCommandNumber)
{
    simpleCommandNumber->print();
    return NULL;
}
