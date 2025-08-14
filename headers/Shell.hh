#ifndef shell_hh
#define shell_hh

#include "ListCommands.hh"
#include "PipeCommand.hh"
#include "IfCommand.hh"
#include "WhileCommand.hh"
#include "ForCommand.hh"

#include <stack>
extern char * path;

class Shell {

public:
  int _level; // Only outer level executes.
  bool _enablePrompt;
  ListCommands * _listCommands;
  SimpleCommand *_simpleCommand;
  PipeCommand * _pipeCommand;
  IfCommand * _ifCommand;
  WhileCommand * _whileCommand;
  ForCommand *_forCommand;
  Command * _currentCommand;
  std::stack<WhileCommand *> _whileStack;
  std::stack<ListCommands *> _listStack;
  std::stack<ForCommand *> _forStack;

  static Shell * TheShell;

  Shell();
  void execute();
  void print();
  void clear();
  void prompt();

};

#endif
