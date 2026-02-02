%code requires{
#include "ast.h"
}

%{
#include <stdio.h>
#include "ast.h"
ASTNode *root;
int yylex(void);
void yyerror(const char *s);
extern int yylineno;
%}

%locations

%union {
    int int_val;
    char *id_name;
    ASTNode *node;
}

%token VAR IF ELSE WHILE
%token <int_val> INTEGER
%token <id_name> IDENTIFIER
%token PLUS MINUS MUL DIV
%token LT GT LE GE EQ NEQ
%token ASSIGN
%token LPAREN RPAREN
%token LBRACE RBRACE
%token SEMICOLON

%type <node> program statement statement_list block
%type <node> variable_decl assignment if_statement while_statement
%type <node> expression equality comparison additive multiplicative unary primary
%type <node> lvalue

%%

program: statement_list { root = $1; };

statement_list:
      statement statement_list { 
          $$ = make_stmt_list_node($1, $2); 
          $$->line = $1 ? $1->line : @1.first_line;
      }
    | statement { 
          $$ = make_stmt_list_node($1, NULL); 
          $$->line = $1 ? $1->line : @1.first_line;
      }
;

statement:
      variable_decl
    | assignment
    | if_statement
    | while_statement
    | block
;

block:
    LBRACE statement_list RBRACE { 
        $$ = make_block_node($2); 
        $$->line = @1.first_line;
    }
;

variable_decl:
      VAR IDENTIFIER SEMICOLON { 
          $$ = make_var_decl_node($2, NULL); 
          $$->line = @1.first_line;
      }
    | VAR IDENTIFIER ASSIGN expression SEMICOLON { 
          $$ = make_var_decl_node($2, $4); 
          $$->line = @1.first_line;
      }
;

lvalue:
    IDENTIFIER { 
        $$ = make_id_node($1); 
        $$->line = @1.first_line;
    }
;

assignment:
    lvalue ASSIGN expression SEMICOLON { 
        $$ = make_assign_node($1, $3); 
        $$->line = @1.first_line;
    }
;

if_statement:
      IF LPAREN expression RPAREN statement { 
          $$ = make_if_node($3, $5, NULL); 
          $$->line = @1.first_line;
      }
    | IF LPAREN expression RPAREN statement ELSE statement { 
          $$ = make_if_node($3, $5, $7); 
          $$->line = @1.first_line;
      }
;

while_statement:
    WHILE LPAREN expression RPAREN statement { 
        $$ = make_while_node($3, $5); 
        $$->line = @1.first_line;
    }
;

expression: equality;

equality:
      comparison
    | equality EQ comparison { $$ = make_binop_node(OP_EQ, $1, $3); $$->line = @1.first_line; }
    | equality NEQ comparison { $$ = make_binop_node(OP_NE, $1, $3); $$->line = @1.first_line; }
;

comparison:
      additive
    | comparison LT additive { $$ = make_binop_node(OP_LT, $1, $3); $$->line = @1.first_line; }
    | comparison GT additive { $$ = make_binop_node(OP_GT, $1, $3); $$->line = @1.first_line; }
    | comparison LE additive { $$ = make_binop_node(OP_LE, $1, $3); $$->line = @1.first_line; }
    | comparison GE additive { $$ = make_binop_node(OP_GE, $1, $3); $$->line = @1.first_line; }
;

additive:
      multiplicative
    | additive PLUS multiplicative { $$ = make_binop_node(OP_ADD, $1, $3); $$->line = @1.first_line; }
    | additive MINUS multiplicative { $$ = make_binop_node(OP_SUB, $1, $3); $$->line = @1.first_line; }
;

multiplicative:
      unary
    | multiplicative MUL unary { $$ = make_binop_node(OP_MUL, $1, $3); $$->line = @1.first_line; }
    | multiplicative DIV unary { $$ = make_binop_node(OP_DIV, $1, $3); $$->line = @1.first_line; }
;

unary:
      primary
    | MINUS unary { $$ = make_binop_node(OP_SUB, make_int_node(0), $2); $$->line = @1.first_line; }
;

primary:
      INTEGER { $$ = make_int_node($1); $$->line = @1.first_line; }
    | IDENTIFIER { $$ = make_id_node($1); $$->line = @1.first_line; }
    | LPAREN expression RPAREN { $$ = $2; }
;

%%

void yyerror(const char *s) {
    printf("Parse error at line %d: %s\n", yylloc.first_line, s);
}
