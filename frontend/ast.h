//
// Created by Dimitar Anastassov on 28.09.26.
//

#ifndef BOMI_AST_H
#define BOMI_AST_H

#include <stdio.h>
#include <stddef.h>
#include <assert.h>
#include "data_structures/linkedList.h"
#include "data_structures/container_of.h"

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
    // specifiers
    NODE_TYPE_SPECIFIER,
    // declarators
    NODE_IDENTIFIER_DECLARATOR, NODE_FUNCTION_DECLARATOR, NODE_POINTER_DECLARATOR,
    // statements
    NODE_COMPOUND_STATEMENT, NODE_RETURN_STATEMENT, NODE_IF_STATEMENT, NODE_WHILE_STATEMENT, NODE_FOR_STATEMENT,
    // expressions
    NODE_IDENTIFIER, NODE_INTEGER_CONSTANT, NODE_UNARY_EXPRESSION,
    NODE_BINARY_EXPRESSION, NODE_ASSIGNMENT_EXPRESSION, NODE_CALL_EXPRESSION,
} NodeType;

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
typedef struct { Node base; char* name; }                                   IdentifierDeclaratorNode;
typedef struct { Node base; struct LinkedList* parameters; Node* inner; }   FunctionDeclaratorNode;
typedef struct { Node base; Node* inner; }                                  PointerDeclaratorNode;   /* one '*': a pointer to what inner declares */

// statements
typedef struct { Node base; struct LinkedList* items; }                                     CompoundStatementNode;
typedef struct { Node base; Node* value; }                                                  ReturnStatementNode;
typedef struct { Node base; Node* expression; Node* statement; Node* else_statement; }      IfStatementNode;
typedef struct { Node base; Node* expression; Node* statement; }                            WhileStatementNode;
typedef struct { Node base; Node* expression_statement_1; Node* expression_statement_2;
                Node* expression; Node* statement;}                                         ForStatementNode;

// expressions
typedef struct { Node base; char* name; }                                                           IdentifierExpressionNode;
typedef struct { Node base; long value; }                                                           IntegerConstantNode;
typedef struct { Node base; Op op; Node* left; Node* right; }                                       BinaryExpressionNode;
typedef struct { Node base; Op op; Node* operand; }                                                 UnaryExpressionNode;
typedef struct { Node base; Op op; Node* target; Node* value; }                                     AssignmentExpressionNode;
typedef struct { Node base; Node* callee; struct LinkedList* arguments; }                           CallExpressionNode;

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
Node* new_pointer_declarator(Node* inner);

// statements
Node* new_compound_statement(struct LinkedList* items);
Node* new_return_statement(Node* value);
Node* new_if_statement(Node* expression, Node* statement, Node* else_statement);
Node* new_while_statement(Node* expression, Node* statement);
Node* new_for_statement(Node* expression_statement_1, Node* expression_statement_2, Node* expression, Node* statement);

// expressions
Node* new_identifier_expression(char* name);
Node* new_integer_constant(long value);
Node* new_unary_expression(Op op, Node* operand);
Node* new_binary_expression(Op op, Node* left, Node* right);
Node* new_assignment_expression(Op op, Node* target, Node* value);
Node* new_call_expression(Node* callee, struct LinkedList* arguments);

// debugging and cleanup
const char* op_name(Op op);
void        print_tree(const Node* node, FILE* out);
void        free_tree(Node* node);

#endif //BOMI_AST_H
