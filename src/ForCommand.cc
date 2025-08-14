
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <cstring>
#include <regex>
#include <algorithm>
#include <functional>

#include "Command.hh"
#include "SimpleCommand.hh"
#include "ForCommand.hh"

ForCommand::ForCommand() {
    _condition = NULL;
    _listCommands =  NULL;
    _forVar = NULL;
}
bool forMyStrCmp(const std::string * str1, const std::string * str2) {
  return *str1 < *str2;
}

void forExpandWildcard(std::vector<std::string *> * ptr, const char * prefix, const char * suffix) {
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
    forExpandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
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
          forExpandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
        }
      }
      else {
        if(std::string(prefix) == "") {
          newPre = ent->d_name;
        }
        else {
          newPre = std::string(prefix) + "/" + ent->d_name;
        }

        forExpandWildcard(ptr, strdup(newPre.c_str()), strdup(newSuf.c_str()));
      }
    }
  }
  closedir(dir);
}

void forSortVec(const char * arg,  std::vector<std::string *> * ptr) {
  std::vector<std::string *> wildVec;
  std::vector<std::string *> * wildPtr = &wildVec;
  std::string newArg = std::string(arg);
  forExpandWildcard(wildPtr, "", arg);
  std::sort(wildVec.begin(), wildVec.end(), forMyStrCmp);
  if(wildPtr->size() == 0) {
    ptr->push_back((std::string *) new std::string(arg));
  }
  for(unsigned int i = 0; i < wildVec.size(); i++) {
    //printf("wildVec i = %s\n", wildVec[i]->c_str());
    ptr->push_back(wildVec[i]);
  }
  return;
}

void 
ForCommand::insertCondition( SimpleCommand * condition ) {
    _condition = condition;
}

void 
ForCommand::insertListCommands( ListCommands * listCommands) {
    _listCommands = listCommands;
}

void 
ForCommand::clear() {
}

void 
ForCommand::print() {
    printf("FOR [ \n"); 
    this->_condition->print();
    printf("   ]; then\n");
    this->_listCommands->print();
}
  
void 
ForCommand::execute() {
    std::vector<std::string *> args;
    std::vector<std::string *> * ptr = &args;
    for(unsigned int i = 0; i < this->_condition->_arguments.size(); i++) {
      std::string comm = this->_condition->_arguments[i]->c_str();
      size_t startB = comm.find("{");
      size_t endB = 0;
      if(startB != std::string::npos) {
        endB = comm.find("}", startB);
        std::string envVal = comm.substr(startB + 1, endB - startB - 1);
        std::string repComm;
        repComm = getenv(envVal.c_str());
        comm.replace(startB - 1, endB - startB + 2, repComm);
      }
      else {
        forSortVec(comm.c_str(), ptr);
      }
    }
    SimpleCommand * conSave = this->_condition;
    ListCommands * listSave = this->_listCommands;
    for(unsigned int i = 0; i < args.size(); i++) {
      setenv(this->_forVar->c_str(), args[i]->c_str(), 1);
      this->_listCommands->execute();
      this->_listCommands = listSave;
      this->_condition = conSave;
    }
}

