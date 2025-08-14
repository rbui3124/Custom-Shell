

%{

#include <cstring>
#include <pwd.h>
#include "y.tab.hh"

static  void yyunput (int c,char *buf_ptr  );

void myunputc(int c) {
  unput(c);
}

%}

%option noyywrap

%%

"#".*\n {
  /* Discard comments starting with # */
}

\n {
  return NEWLINE;
}

[ \t] {
  /* Discard spaces and tabs */
}

">" {
  return GREAT;
}

"<" {
  return LESS;
}

"|" {
  return PIPE;
}

"2>" {
  return NUMGREAT;
}

">>" {
  return GREATGREAT;
}

">&" {
  return GREATAMPERSAND;
}


">>&" {
  return GREATGREATAMPERSAND;
}

"&" {
  return AMPERSAND;
}

"[" {
  return LBRACKET;
}

"]" {
  return RBRACKET;
}

"if" {
  return IF;
}

"then" {
  return THEN;
}

"fi" {
  return FI;
}

"while" {
  return WHILE;
}

"do" {
  return DO;
}

"done" {
  return DONE;
}

"for" {
  return FOR;
}

"in" {
  return IN;
}

";" {
  return SEMI;
}

source[^\t\n]+ {
  char * fileName = yytext + 7;
  FILE * file = fopen(fileName, "r+");
  if(!file) {
    perror("fopen");
  }
  YY_BUFFER_STATE newBuf = yy_create_buffer(file, YY_BUF_SIZE);
  yypush_buffer_state(newBuf);
  yyparse();
  yypop_buffer_state();
}

\`[^\n]*\` {
  yylval.cpp_string = new std::string(yytext);
  return WORD;
}

\$\([^\n]*\) {
  yylval.cpp_string = new std::string(yytext);
  return WORD;
}

\~[^ \t\n]* {
  std::string newStr = std::string(yytext);
  if(newStr.length() == 1) {
    newStr = getenv("HOME");
  }
  else if(newStr.find("/") != std::string::npos) {
    std::string user = newStr.substr(1, newStr.find("/") - 1);
    std::string homeDir = getpwnam(user.c_str())->pw_dir;
    newStr.replace(0, newStr.find("/"), homeDir);
  }
  else {
    newStr = getpwnam(newStr.substr(1, std::string::npos).c_str())->pw_dir;
  }
  yylval.cpp_string = new std::string(newStr);
  return WORD;
}

[^ \t\n;&]*\\[^ \t\n\]*[^ \t\n;] {
  std::string newStr = std::string(yytext);
  std::size_t found = newStr.find('\\');
  while(found != -1) {
    newStr = newStr.substr(0, found) + newStr.substr(found + 1, std::string::npos);
    found = newStr.find('\\', found + 1);
  }
  yylval.cpp_string = new std::string(newStr);
  return WORD;
}

\"[^\n\"]*\" {
  yylval.cpp_string = new std::string(yytext + 1, yyleng - 2);
  return WORD;
}

[^ \|>\t\n;][^ \|>\t\n;]*  {
  /* Assume that file names have only alpha chars */
  yylval.cpp_string = new std::string(yytext);
  return WORD;
}

