//
// Created by Dimitar Anastassov on 28.09.26.
//

#ifndef BOMI_AST_H
#define BOMI_AST_H

#include <stdio.h>
#include <stddef.h>
#include <assert.h>
#include "data_structures/linkedList.h"

#define container_of(member_ptr, container_type, member_name) \
    ((container_type*)((char*)(member_ptr) - offsetof(container_type, member_name)))

#define AS(node, container_type, expected_type) \
    (assert((node)->type == (expected_type)), container_of(node, container_type, base))

typedef enum {
    /* arithmetic */
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    /* shift */
    OP_SHL, OP_SHR,
    /* relational */
    OP_LT, OP_GT, OP_LE, OP_GE,
    /* equality */
    OP_EQ, OP_NE,
    /* bitwise */
    OP_BAND, OP_BXOR, OP_BOR,
    /* logical */
    OP_LAND, OP_LOR,
    /* assignment */
    OP_ASSIGN, OP_MUL_ASSIGN, OP_DIV_ASSIGN, OP_MOD_ASSIGN, OP_ADD_ASSIGN,
    OP_SUB_ASSIGN, OP_SHL_ASSIGN, OP_SHR_ASSIGN, OP_AND_ASSIGN,
    OP_XOR_ASSIGN, OP_OR_ASSIGN,
    /* comma */
    OP_COMMA,
    /* unary */
    OP_NEG, OP_POS, OP_BNOT, OP_LNOT, OP_ADDR, OP_DEREF,
    OP_PRE_INC, OP_PRE_DEC, OP_POST_INC, OP_POST_DEC, OP_SIZEOF,
} Op;

typedef enum { TK_VOID, TK_INT} TypeKeyword;

typedef enum {
    // declarations
    NODE_TRANSLATION_UNIT, NODE_FUNCTION_DEFINITION, NODE_DECLARATION,
    NODE_INIT_DECLARATOR, NODE_INITIALIZER_LIST, NODE_PARAMETER_DECLARATION,
    // types
    NODE_TYPE_SPECIFIER,
    // declarators
    NODE_IDENTIFIER_DECLARATOR, NODE_FUNCTION_DECLARATOR,
    // statements
    NODE_COMPOUND_STATEMENT, NODE_RETURN_STATEMENT,
    // expressions
    NODE_IDENTIFIER, NODE_INTEGER_CONSTANT, NODE_UNARY_EXPRESSION,
    NODE_BINARY_EXPRESSION, NODE_ASSIGNMENT_EXPRESSION,
} NodeType;

// typedef struct { long value; }                                                          NumNode; // constNode
// typedef struct { Op op; Node* l; Node* r; }                                             BinOpNode; // oprerationNode
// typedef struct { char* name; struct LinkedList* body; TypeKind return_type;}            FuncNode; // int x(int z, int d) { } Decl -> decl func
// typedef struct { struct LinkedList* program; }                                          ProgramNode; //
// typedef struct { Node* expr; }                                                          ReturnNode;
// typedef struct { TypeKind type; char* name; Node* init; }                               DeclNode; // int x; int x = 10;
// typedef struct { char* name; }                                                          VarNode; // x += 4 -> x = x + 4
// typedef struct { Op op; Node* target; Node* value; }                                    AssignNode;
// typedef struct { Node* expr; }                                                          ExprStmtNode;
// typedef struct { Op op; Node* operand; }                                                UnaryNode;

// new structures that are relevant for the grammar

typedef struct Node{ NodeType type; struct Node* next; } Node;

// declarations
typedef struct { Node base; struct LinkedList* declarations; }                                      TranslationUnitNode;
typedef struct { Node base; struct LinkedList* specifiers; Node* declarator; Node* body; }          FunctionDefinitionNode;
typedef struct { Node base; struct LinkedList* specifiers; struct LinkedList* init_declarators; }   DeclarationNode;
typedef struct { Node base; Node* declarator; Node* initializer; }                                  InitDeclaratorNode;
typedef struct { Node base; struct LinkedList* items; }                                             InitializerListNode;
typedef struct { Node base; struct LinkedList* specifiers; Node* declarator; }                      ParameterDeclarationNode;

// specifiers
typedef struct { Node base; TypeKeyword keyword; }                                                  TypeSpecifierNode;

// declarators
typedef struct { Node base; char* name; }                                                           IdentifierDeclaratorNode;
typedef struct { Node base;  struct LinkedList* parameters; Node* inner; }                          FunctionDeclaratorNode;

// statements
typedef struct { Node base; struct LinkedList* items; }                                             CompoundStatementNode;
typedef struct { Node base; Node* value; }                                                          ReturnStatementNode;

// expressions
typedef struct { Node base; char* name; }                                                           IdentifierExpressionNode;
typedef struct { Node base; long value; }                                                           IntegerConstantNode;
typedef struct { Node base; Op op; Node* left; Node* right; }                                       BinaryExpressionNode;
typedef struct { Node base; Op op; Node* operand; }                                                 UnaryExpressionNode;
typedef struct { Node base; Op op; Node* target; Node* value; }                                     AssignmentExpressionNode;

// struct Node{
//     NodeType type;
//     Node*    next;
//     union {
//         NumNode         num;
//         BinOpNode       binop;
//         FuncNode        func;
//         ProgramNode     program;
//         ReturnNode      ret;
//         DeclNode        decl;
//         VarNode         var;
//         AssignNode      assign;
//         ExprStmtNode    expr_stmt;
//         UnaryNode       unary;
//     };
// };

// Node* new_num(long value);
// Node* new_binop(Op op, Node* left, Node* right);
// Node* new_neg(Node* operand);
// Node* new_func(char* name, struct LinkedList* body, TypeKind return_type);
// Node* new_program(struct LinkedList* program);
// Node* new_return(Node* expr);
// Node* new_decl(TypeKind type, char* name, Node* init);
// Node* new_var(char* name);
// Node* new_assign(Op op, Node* target, Node* value);
// Node* new_expr_stmt(Node* expr);
// Node* new_unary(Op op, Node* operand);
//
// void list_append(struct LinkedList* dst, struct LinkedList* src);

// declarations
Node* new_translation_unit(struct LinkedList* declarations);
Node* new_function_definition(struct LinkedList* specifiers, Node* declarator, Node* body);
Node* new_declaration(struct LinkedList* specifiers, struct LinkedList* init_declarators);
Node* new_init_declarator(Node* declarator, Node* initializer);
Node* new_initializer_list(struct LinkedList* items);
Node* new_parameter_declaration(struct LinkedList* specifiers, Node* declarator);

// specifiers
Node* new_type_specifier(TypeKeyword keyword);

// declarators
Node* new_identifier_declarator(char* name);
Node* new_function_declarator(Node* inner, struct LinkedList* parameters);

// statements
Node* new_compound_statement(struct LinkedList* items);
Node* new_return_statement(Node* value);

// expressions
Node* new_identifier_expression(char* name);
Node* new_integer_constant(long value);
Node* new_unary_expression(Op op, Node* operand);
Node* new_binary_expression(Op op, Node* left, Node* right);
Node* new_assignment_expression(Op op, Node* target, Node* value);

// debugging and cleanup
const char* op_name(Op op);
void        print_tree(const Node* node, FILE* out);
void        free_tree(Node* node);

#endif //BOMI_AST_H
