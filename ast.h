#ifndef AST_H
#define AST_H

typedef enum {
    AST_INT,
    AST_ID,
    AST_BINOP,
    AST_ASSIGN,
    AST_VAR_DECL,
    AST_STMT_LIST,
    AST_BLOCK,
    AST_IF,
    AST_WHILE
} ASTNodeType;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV,
    OP_LT, OP_GT, OP_LE, OP_GE,
    OP_EQ, OP_NE
} BinOpType;

typedef struct ASTNode {
    ASTNodeType type;
    int line;           /* Source line number */

    int int_value;
    char *id_name;
    BinOpType op;

    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *third;
} ASTNode;

/* constructors - now take line number */
ASTNode *make_int_node(int value);
ASTNode *make_id_node(char *name);
ASTNode *make_binop_node(BinOpType op, ASTNode *l, ASTNode *r);
ASTNode *make_assign_node(ASTNode *id, ASTNode *expr);
ASTNode *make_var_decl_node(char *name, ASTNode *init);
ASTNode *make_stmt_list_node(ASTNode *stmt, ASTNode *next);
ASTNode *make_block_node(ASTNode *stmts);
ASTNode *make_if_node(ASTNode *cond, ASTNode *then_s, ASTNode *else_s);
ASTNode *make_while_node(ASTNode *cond, ASTNode *body);

/* execution */
int  eval_expr(ASTNode *expr);
void exec_stmt(ASTNode *stmt);

/* pretty print */
void print_ast(ASTNode *root, int unused);

/* symbol table dump */
void dump_symbol_table(void);

#endif
