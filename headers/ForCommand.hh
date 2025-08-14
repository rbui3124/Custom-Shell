#ifndef forcommand_hh
#define forcommand_hh

#include "Command.hh"
#include "SimpleCommand.hh"
#include "ListCommands.hh"

// Command Data Structure

class ForCommand : public Command {
public:
  SimpleCommand * _condition;
  ListCommands * _listCommands; 
  std::string * _forVar;

  ForCommand();
  void insertCondition( SimpleCommand * condition );
  void insertListCommands( ListCommands * listCommands);

  void clear();
  void print();
  void execute();

};

#endif
