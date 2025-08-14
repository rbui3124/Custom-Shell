


%code requires 
{
#include <string>

#if __cplusplus > 199711L
#define register      // Deprecated in C++11 so remove the keyword
#endif
}

%union
{
  char        *string_val;
  // Example of using a c++ type in yacc
  std::string *cpp_string;
}

%token <cpp_string> WORD
%token NOTOKEN GREAT GREATGREAT NUMGREAT GREATAMPERSAND GREATGREATAMPERSAND
%token AMPERSAND PIPE LESS NEWLINE IF FI THEN LBRACKET RBRACKET SEMI
%token DO DONE WHILE FOR IN

%{
//#define yylex yylex
#include <cstdio>
#include "Shell.hh"

void yyerror(const char * s);
int yylex();
%}

%%

goal: command_list;

arg_list:
        arg_list WORD { 
          Shell::TheShell->_simpleCommand->insertArgument( $2 ); }
        | /*empty string*/
	;

cmd_and_args:
  	WORD { 
          Shell::TheShell->_simpleCommand = new SimpleCommand(); 
          Shell::TheShell->_simpleCommand->insertArgument( $1 );
        } 
        arg_list
	;

pipe_list:
        cmd_and_args 
	    { 
		Shell::TheShell->_pipeCommand->insertSimpleCommand( 
		    Shell::TheShell->_simpleCommand ); 
		Shell::TheShell->_simpleCommand = new SimpleCommand();
	    }
	| pipe_list PIPE cmd_and_args
	    {
    Shell::TheShell->_pipeCommand->insertSimpleCommand( Shell::TheShell->_simpleCommand );
    Shell::TheShell->_simpleCommand = new SimpleCommand();
	    }
	;

io_modifier:
	   GREATGREAT WORD
      {
    if ( Shell::TheShell->_pipeCommand->_outFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_outFile = $2;
      }
    Shell::TheShell->_pipeCommand->_append = true;
    Shell::TheShell->_pipeCommand->_redir += 1;
      }
   | NUMGREAT WORD
      {
    if ( Shell::TheShell->_pipeCommand->_errFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_errFile = $2;
    }
    Shell::TheShell->_pipeCommand->_redir += 1;
      }
	 | GREAT WORD 
	    {
    if ( Shell::TheShell->_pipeCommand->_outFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_outFile = $2;
		}
    Shell::TheShell->_pipeCommand->_redir += 1;
	    }
	 | GREATGREATAMPERSAND WORD
      {
    if ( Shell::TheShell->_pipeCommand->_outFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_outFile = $2;
      }
    if ( Shell::TheShell->_pipeCommand->_errFile ) {
      fprintf(stderr, "Ambiguous ouput redirect.");
    }
    else {
      Shell::TheShell->_pipeCommand->_errFile = new std::string( $2->c_str() );
      }
    Shell::TheShell->_pipeCommand->_append = true;
    Shell::TheShell->_pipeCommand->_redir += 1;
      }
	 | GREATAMPERSAND WORD
      {
    if ( Shell::TheShell->_pipeCommand->_outFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_outFile = $2;
      }
    if ( Shell::TheShell->_pipeCommand->_errFile ) {
      fprintf(stderr, "Ambiguous ouput redirect.");
    }
    else {
      Shell::TheShell->_pipeCommand->_errFile = new std::string( $2->c_str() );
    }
    Shell::TheShell->_pipeCommand->_redir += 1;
      }
	 | LESS WORD
      {
    if ( Shell::TheShell->_pipeCommand->_inFile ) {
      fprintf(stderr, "Ambiguous output redirect.\n");
    }
    else {
      Shell::TheShell->_pipeCommand->_inFile = $2;
    }
    Shell::TheShell->_pipeCommand->_redir += 1;
      }
	;

io_modifier_list:
	io_modifier_list io_modifier
	| /*empty*/
	;

background_optional: 
	AMPERSAND 
    {
  Shell::TheShell->_pipeCommand->_background = true;
    }
	| /*empty*/
	;

SEPARATOR:
	NEWLINE
	| SEMI
	;

command_line:
	 pipe_list io_modifier_list background_optional SEPARATOR 
         { 
	    Shell::TheShell->_listCommands->
		insertCommand(Shell::TheShell->_pipeCommand);
	    Shell::TheShell->_pipeCommand = new PipeCommand(); 
         }
        | if_command SEPARATOR 
         {
	    Shell::TheShell->_listCommands->
		insertCommand(Shell::TheShell->_ifCommand);
         }
        | while_command SEPARATOR
        {
      Shell::TheShell->_listCommands->
    insertCommand(Shell::TheShell->_whileCommand);
    if(Shell::TheShell->_whileStack.size() != 0) {
      Shell::TheShell->_whileCommand = Shell::TheShell->_whileStack.top();
      Shell::TheShell->_whileStack.pop();
    }
        }
        | for_command SEPARATOR {
      Shell::TheShell->_listCommands->
    insertCommand(Shell::TheShell->_forCommand);
    if(!Shell::TheShell->_forStack.empty()) {
      Shell::TheShell->_forCommand = Shell::TheShell->_forStack.top();
      Shell::TheShell->_forStack.pop();
    }
        }
        | SEPARATOR /*accept empty cmd line*/
        | error SEPARATOR {yyerrok; Shell::TheShell->clear(); }
	;          /*error recovery*/

command_list :
     command_line 
	{ 
	   Shell::TheShell->execute();
	}
     | 
     command_list command_line 
	{
	    Shell::TheShell->execute();
	}
     ;  /* command loop*/

if_command:
    IF LBRACKET 
	{ 
	    Shell::TheShell->_level++; 
	    Shell::TheShell->_ifCommand = new IfCommand();
	} 
    arg_list RBRACKET SEMI THEN 
	{
	    Shell::TheShell->_ifCommand->insertCondition( 
		    Shell::TheShell->_simpleCommand);
	    Shell::TheShell->_simpleCommand = new SimpleCommand();
	}
    command_list FI 
	{ 
	    Shell::TheShell->_level--; 
	    Shell::TheShell->_ifCommand->insertListCommands( 
		    Shell::TheShell->_listCommands);
	    Shell::TheShell->_listCommands = new ListCommands();
	}
    ;

while_command:
    WHILE LBRACKET 
	{ 
	    Shell::TheShell->_level++;
      if(Shell::TheShell->_level > 1) {
        Shell::TheShell->_whileStack.push(Shell::TheShell->_whileCommand);
        Shell::TheShell->_listStack.push(Shell::TheShell->_listCommands);
      }
      Shell::TheShell->_listCommands = new ListCommands();
	    Shell::TheShell->_whileCommand = new WhileCommand();
	} 
    arg_list RBRACKET SEMI DO 
	{
	    Shell::TheShell->_whileCommand->insertCondition( 
	    Shell::TheShell->_simpleCommand);
	    Shell::TheShell->_simpleCommand = new SimpleCommand();
	}
    command_list DONE 
	{ 
	    Shell::TheShell->_level--; 
	    Shell::TheShell->_whileCommand->insertListCommands( 
		    Shell::TheShell->_listCommands);
      Shell::TheShell->_listCommands = new ListCommands();
      if(Shell::TheShell->_whileStack.size() != 0) {
        Shell::TheShell->_listCommands = Shell::TheShell->_listStack.top();
        Shell::TheShell->_listStack.pop();
      }
	}
    ;

for_command:
    FOR WORD IN
	{ 
	    Shell::TheShell->_level++; 
      if(Shell::TheShell->_level > 1) {
        Shell::TheShell->_forStack.push(Shell::TheShell->_forCommand);
        Shell::TheShell->_listStack.push(Shell::TheShell->_listCommands);
      }
	    Shell::TheShell->_forCommand = new ForCommand();
      Shell::TheShell->_listCommands = new ListCommands();
      Shell::TheShell->_forCommand->_forVar = $2;
	} 
    arg_list SEMI DO 
	{
	    Shell::TheShell->_forCommand->insertCondition( 
		     Shell::TheShell->_simpleCommand);
	    Shell::TheShell->_simpleCommand = new SimpleCommand();
	}
    command_list DONE 
	{ 
	    Shell::TheShell->_level--; 
      Shell::TheShell->_forCommand->insertListCommands(
        Shell::TheShell->_listCommands);
      Shell::TheShell->_listCommands = new ListCommands();
      if(Shell::TheShell->_forStack.size() != 0) {
        Shell::TheShell->_listCommands = Shell::TheShell->_listStack.top();
        Shell::TheShell->_listStack.pop();
      }
	}
    ;
%%

void
yyerror(const char * s)
{
  fprintf(stderr,"%s", s);
}

#if 0
main()
{
  yyparse();
}
#endif
