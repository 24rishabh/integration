%{
#include "parser.tab.h"
#include <stdlib.h>
#include <string.h>

/* Update yylloc for Bison locations */
#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno;
%}

%option yylineno

DIGIT      [0-9]
ID_START   [a-zA-Z_]
ID_CHAR    [a-zA-Z0-9_]

%%
"var"      return VAR;
"if"       return IF;
"else"     return ELSE;
"while"    return WHILE;

"=="       return EQ;
"!="       return NEQ;
"<="       return LE;
">="       return GE;

"="        return ASSIGN;
"<"        return LT;
">"        return GT;
"+"        return PLUS;
"-"        return MINUS;
"*"        return MUL;
"/"        return DIV;
";"        return SEMICOLON;
"("        return LPAREN;
")"        return RPAREN;
"{"        return LBRACE;
"}"        return RBRACE;

{DIGIT}+ {
    yylval.int_val = atoi(yytext);
    return INTEGER;
}

{ID_START}{ID_CHAR}* {
    yylval.id_name = strdup(yytext);
    return IDENTIFIER;
}

[ \t\r]+   ;
\n         ;
"//".* ;
"/*"([^*]|\*+[^*/])*\*+"/" ;
. { printf("Unknown char: %s\n", yytext); }

%%
int yywrap() { return 1; }
