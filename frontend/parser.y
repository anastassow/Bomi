%code requires {
#include <stdio.h>
#include <string.h>
#include "frontend/ast.h"
#include "ir/lower.h"
#include "analysis/analyze.h"
#include "ir/ir.h"
#include "backend/codegen.h"
}

%code {
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
int yylex(void);
void yyerror(const char *s);

IrProgram* p;
Node* root;

/* for C that bomi parses but cannot compile yet: report it and stop parsing.
 * free the rule's own values first: Bison does not free them after YYERROR */
#define NOT_SUPPORTED(what) do { yyerror(what " not supported yet"); YYERROR; } while (0)
}

/* what Bison frees when it gives up on a syntax error */
%destructor { free_tree($$); } <n>
%destructor { list_free($$); } <list>
%destructor { free($$); } <s>
%destructor { } translation_unit	/* root owns this list: main frees it */

%union {
	struct Node* n;
	char* s;
	long ival;
	LinkedList* list;
	Op op;
}

%token PTR_OP INC_OP DEC_OP LEFT_OP RIGHT_OP LE_OP GE_OP EQ_OP NE_OP
%token AND_OP OR_OP MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN ADD_ASSIGN
%token SUB_ASSIGN LEFT_ASSIGN RIGHT_ASSIGN AND_ASSIGN
%token XOR_ASSIGN OR_ASSIGN TYPE_NAME

%token <s> IDENTIFIER
%token STRING_LITERAL SIZEOF

%token <ival> CONSTANT

%token TYPEDEF EXTERN STATIC AUTO REGISTER
%token CHAR SHORT INT LONG SIGNED UNSIGNED FLOAT DOUBLE CONST VOLATILE VOID
%token STRUCT UNION ENUM ELLIPSIS

/* expressions */
%type <n> primary_expression postfix_expression unary_expression cast_expression
%type <n> multiplicative_expression additive_expression shift_expression
%type <n> relational_expression equality_expression and_expression
%type <n> exclusive_or_expression inclusive_or_expression logical_and_expression
%type <n> logical_or_expression conditional_expression assignment_expression
%type <n> expression constant_expression
%type <list> argument_expression_list
%type <op> assignment_operator unary_operator

/* declarations */
%type <list> translation_unit
%type <n> external_declaration function_definition
%type <n> declaration init_declarator initializer
%type <list> declaration_specifiers init_declarator_list initializer_list declaration_list
%type <n> type_specifier
%type <n> declarator direct_declarator parameter_declaration
%type <list> parameter_type_list parameter_list

/* statements */
%type <n> statement labeled_statement compound_statement expression_statement
%type <n> selection_statement iteration_statement jump_statement
%type <list> statement_list
%type <ival> pointer


%token CASE DEFAULT IF ELSE SWITCH WHILE DO FOR GOTO CONTINUE BREAK RETURN

%start translation_unit
%%

primary_expression
	: IDENTIFIER		{ $$ = new_identifier_expression($1); }
	| CONSTANT		{ $$ = new_integer_constant($1); }
	| STRING_LITERAL	{ $$ = NULL; NOT_SUPPORTED("string literals"); }
	| '(' expression ')'	{ $$ = $2; }
	;

postfix_expression
	: primary_expression
	| postfix_expression '[' expression ']'			{ free_tree($1); free_tree($3); $$ = NULL; NOT_SUPPORTED("arrays"); }
	| postfix_expression '(' ')'				{ $$ = new_call_expression($1, NULL); }
	| postfix_expression '(' argument_expression_list ')'	{ $$ = new_call_expression($1, $3); }
	| postfix_expression '.' IDENTIFIER			{ free_tree($1); free($3); $$ = NULL; NOT_SUPPORTED("struct members"); }
	| postfix_expression PTR_OP IDENTIFIER			{ free_tree($1); free($3); $$ = NULL; NOT_SUPPORTED("struct members"); }
	| postfix_expression INC_OP				{ $$ = new_unary_expression(OP_POST_INC, $1); }
	| postfix_expression DEC_OP				{ $$ = new_unary_expression(OP_POST_DEC, $1); }
	;

argument_expression_list
	: assignment_expression					{ $$ = list_new(); list_push($$, $1); }
	| argument_expression_list ',' assignment_expression	{ $$ = $1; list_push($$, $3); }
	;

unary_expression
	: postfix_expression
	| INC_OP unary_expression 		{ $$ = new_unary_expression(OP_PRE_INC, $2); }
	| DEC_OP unary_expression 		{ $$ = new_unary_expression(OP_PRE_DEC, $2); }
	| unary_operator cast_expression 	{ $$ = new_unary_expression($1, $2); }
	| SIZEOF unary_expression 		{ free_tree($2); $$ = NULL; NOT_SUPPORTED("sizeof"); }
	| SIZEOF '(' type_name ')'		{ $$ = NULL; NOT_SUPPORTED("sizeof"); }
	;

unary_operator
	: '&'	{ $$ = OP_ADDR; }
	| '*'	{ $$ = OP_DEREF; }
	| '+'	{ $$ = OP_POS; }
	| '-'	{ $$ = OP_NEG; }
	| '~'	{ $$ = OP_BNOT; }
	| '!'	{ $$ = OP_LNOT; }
	;

cast_expression
	: unary_expression
	| '(' type_name ')' cast_expression	{ free_tree($4); $$ = NULL; NOT_SUPPORTED("casts"); }
	;

multiplicative_expression
	: cast_expression
	| multiplicative_expression '*' cast_expression { $$ = new_binary_expression(OP_MUL, $1, $3); }
	| multiplicative_expression '/' cast_expression	{ $$ = new_binary_expression(OP_DIV, $1, $3); }
	| multiplicative_expression '%' cast_expression { $$ = new_binary_expression(OP_MOD, $1, $3); }
	;

additive_expression
	: multiplicative_expression
	| additive_expression '+' multiplicative_expression { $$ = new_binary_expression(OP_ADD, $1, $3); }
	| additive_expression '-' multiplicative_expression { $$ = new_binary_expression(OP_SUB, $1, $3); }
	;

shift_expression
	: additive_expression
	| shift_expression LEFT_OP additive_expression	{ $$ = new_binary_expression(OP_SHL, $1, $3); }
	| shift_expression RIGHT_OP additive_expression	{ $$ = new_binary_expression(OP_SHR, $1, $3); }
	;

relational_expression
	: shift_expression
	| relational_expression '<' shift_expression	{ $$ = new_binary_expression(OP_LT, $1, $3); }
	| relational_expression '>' shift_expression	{ $$ = new_binary_expression(OP_GT, $1, $3); }
	| relational_expression LE_OP shift_expression	{ $$ = new_binary_expression(OP_LE, $1, $3); }
	| relational_expression GE_OP shift_expression	{ $$ = new_binary_expression(OP_GE, $1, $3); }
	;

equality_expression
	: relational_expression
	| equality_expression EQ_OP relational_expression	{ $$ = new_binary_expression(OP_EQ, $1, $3); }
	| equality_expression NE_OP relational_expression	{ $$ = new_binary_expression(OP_NE, $1, $3); }
	;

and_expression
	: equality_expression
	| and_expression '&' equality_expression { $$ = new_binary_expression(OP_BAND, $1, $3); }
	;

exclusive_or_expression
	: and_expression
	| exclusive_or_expression '^' and_expression { $$ = new_binary_expression(OP_BXOR, $1, $3); }
	;

inclusive_or_expression
	: exclusive_or_expression
	| inclusive_or_expression '|' exclusive_or_expression { $$ = new_binary_expression(OP_BOR, $1, $3); }
	;

logical_and_expression
	: inclusive_or_expression
	| logical_and_expression AND_OP inclusive_or_expression	{ $$ = new_binary_expression(OP_LAND, $1, $3); }
	;

logical_or_expression
	: logical_and_expression
	| logical_or_expression OR_OP logical_and_expression	{ $$ = new_binary_expression(OP_LOR, $1, $3); }
	;

conditional_expression
	: logical_or_expression
	| logical_or_expression '?' expression ':' conditional_expression	{ free_tree($1); free_tree($3); free_tree($5); $$ = NULL; NOT_SUPPORTED("the ?: operator"); }
	;

assignment_expression
	: conditional_expression
	| unary_expression assignment_operator assignment_expression { $$ = new_assignment_expression($2, $1, $3); }
	;

assignment_operator
	: '='		{ $$ = OP_ASSIGN; }
	| MUL_ASSIGN	{ $$ = OP_MUL_ASSIGN; }
	| DIV_ASSIGN	{ $$ = OP_DIV_ASSIGN; }
	| MOD_ASSIGN	{ $$ = OP_MOD_ASSIGN; }
	| ADD_ASSIGN	{ $$ = OP_ADD_ASSIGN; }
	| SUB_ASSIGN	{ $$ = OP_SUB_ASSIGN; }
	| LEFT_ASSIGN	{ $$ = OP_SHL_ASSIGN; }
	| RIGHT_ASSIGN	{ $$ = OP_SHR_ASSIGN; }
	| AND_ASSIGN	{ $$ = OP_AND_ASSIGN; }
	| XOR_ASSIGN	{ $$ = OP_XOR_ASSIGN; }
	| OR_ASSIGN	{ $$ = OP_OR_ASSIGN; }
	;

expression
	: assignment_expression
	| expression ',' assignment_expression	{ $$ = new_binary_expression(OP_COMMA, $1, $3); }
	;

constant_expression
	: conditional_expression
	;

declaration
	: declaration_specifiers ';'				{ $$ = new_declaration($1, list_new()); }
	| declaration_specifiers init_declarator_list ';'	{ $$ = new_declaration($1, $2); }
	;

/* right-recursive: the words after the first one are parsed first,
 * so the first word goes to the front of their list */
declaration_specifiers
	: storage_class_specifier				{ $$ = NULL; NOT_SUPPORTED("storage classes (typedef extern static auto register)"); }
	| storage_class_specifier declaration_specifiers	{ list_free($2); $$ = NULL; NOT_SUPPORTED("storage classes (typedef extern static auto register)"); }
	| type_specifier					{ $$ = list_new(); list_push($$, $1); }
	| type_specifier declaration_specifiers			{ $$ = $2; list_push_front($$, $1); }
	| type_qualifier					{ $$ = NULL; NOT_SUPPORTED("const and volatile"); }
	| type_qualifier declaration_specifiers			{ list_free($2); $$ = NULL; NOT_SUPPORTED("const and volatile"); }
	;

init_declarator_list
	: init_declarator				{ $$ = list_new(); list_push($$, $1); }
	| init_declarator_list ',' init_declarator	{ $$ = $1; list_push($$, $3); }
	;

init_declarator
	: declarator			{ $$ = new_init_declarator($1, NULL); }
	| declarator '=' initializer	{ $$ = new_init_declarator($1, $3); }
	;

storage_class_specifier
	: TYPEDEF
	| EXTERN
	| STATIC
	| AUTO
	| REGISTER
	;

type_specifier
	: VOID				{ $$ = new_type_specifier(TK_VOID); }
	| CHAR				{ $$ = NULL; NOT_SUPPORTED("char"); }
	| SHORT				{ $$ = NULL; NOT_SUPPORTED("short"); }
	| INT				{ $$ = new_type_specifier(TK_INT); }
	| LONG				{ $$ = NULL; NOT_SUPPORTED("long"); }
	| FLOAT				{ $$ = NULL; NOT_SUPPORTED("float"); }
	| DOUBLE			{ $$ = NULL; NOT_SUPPORTED("double"); }
	| SIGNED			{ $$ = NULL; NOT_SUPPORTED("signed"); }
	| UNSIGNED			{ $$ = NULL; NOT_SUPPORTED("unsigned"); }
	| struct_or_union_specifier	{ $$ = NULL; NOT_SUPPORTED("struct and union"); }
	| enum_specifier		{ $$ = NULL; NOT_SUPPORTED("enum"); }
	| TYPE_NAME			{ $$ = NULL; NOT_SUPPORTED("typedef names"); }
	;

struct_or_union_specifier
	: struct_or_union IDENTIFIER '{' struct_declaration_list '}'	{ free($2); }
	| struct_or_union '{' struct_declaration_list '}'
	| struct_or_union IDENTIFIER					{ free($2); }
	;

struct_or_union
	: STRUCT
	| UNION
	;

struct_declaration_list
	: struct_declaration
	| struct_declaration_list struct_declaration
	;

struct_declaration
	: specifier_qualifier_list struct_declarator_list ';'
	;

specifier_qualifier_list
	: type_specifier specifier_qualifier_list	{ free_tree($1); }
	| type_specifier				{ free_tree($1); }
	| type_qualifier specifier_qualifier_list
	| type_qualifier
	;

struct_declarator_list
	: struct_declarator
	| struct_declarator_list ',' struct_declarator
	;

struct_declarator
	: declarator					{ free_tree($1); }
	| ':' constant_expression			{ free_tree($2); }
	| declarator ':' constant_expression		{ free_tree($1); free_tree($3); }
	;

enum_specifier
	: ENUM '{' enumerator_list '}'
	| ENUM IDENTIFIER '{' enumerator_list '}'	{ free($2); }
	| ENUM IDENTIFIER				{ free($2); }
	;

enumerator_list
	: enumerator
	| enumerator_list ',' enumerator
	;

enumerator
	: IDENTIFIER				{ free($1); }
	| IDENTIFIER '=' constant_expression	{ free($1); free_tree($3); }
	;

type_qualifier
	: CONST
	| VOLATILE
	;

declarator
	: pointer direct_declarator	{
		/* one PointerDeclarator per '*':  int **pp  ->  Pointer -> Pointer -> pp
		 * $1 is only the number of stars the pointer rule read; it does not go into the AST */
		Node* d = $2;
		for (int i = 0; i < (int)$1; i++) d = new_pointer_declarator(d);
		$$ = d;
	}
	| direct_declarator
	;

direct_declarator
	: IDENTIFIER					{ $$ = new_identifier_declarator($1); }
	| '(' declarator ')'				{ $$ = $2; }
	| direct_declarator '[' constant_expression ']'	{ free_tree($1); free_tree($3); $$ = NULL; NOT_SUPPORTED("arrays"); }
	| direct_declarator '[' ']'			{ free_tree($1); $$ = NULL; NOT_SUPPORTED("arrays"); }
	| direct_declarator '(' parameter_type_list ')'	{ $$ = new_function_declarator($1, $3); }
	| direct_declarator '(' identifier_list ')'	{ free_tree($1); $$ = NULL; NOT_SUPPORTED("K&R parameter lists"); }
	| direct_declarator '(' ')' 			{ $$ = new_function_declarator($1, list_new()); }
	;

pointer
	: '*'					{ $$ = 1; }
	| '*' type_qualifier_list		{ $$ = 1; }
	| '*' pointer				{ $$ = $2 + 1; }
	| '*' type_qualifier_list pointer	{ $$ = $3 + 1; }
	;

type_qualifier_list
	: type_qualifier
	| type_qualifier_list type_qualifier
	;


parameter_type_list
	: parameter_list
	| parameter_list ',' ELLIPSIS	{ list_free($1); $$ = NULL; NOT_SUPPORTED("variadic functions (...)"); }
	;

parameter_list
	: parameter_declaration				{ $$ = list_new(); list_push($$, $1); }
	| parameter_list ',' parameter_declaration	{ $$ = $1; list_push($$, $3); }
	;

parameter_declaration
	: declaration_specifiers declarator		{ $$ = new_parameter_declaration($1, $2); }
	| declaration_specifiers abstract_declarator	{ list_free($1); $$ = NULL; NOT_SUPPORTED("unnamed pointer and array parameters"); }
	| declaration_specifiers			{ $$ = new_parameter_declaration($1, NULL); }
	;

identifier_list
	: IDENTIFIER				{ free($1); }
	| identifier_list ',' IDENTIFIER	{ free($3); }
	;

type_name
	: specifier_qualifier_list
	| specifier_qualifier_list abstract_declarator
	;

abstract_declarator
	: pointer
	| direct_abstract_declarator
	| pointer direct_abstract_declarator
	;

direct_abstract_declarator
	: '(' abstract_declarator ')'
	| '[' ']'
	| '[' constant_expression ']'				{ free_tree($2); }
	| direct_abstract_declarator '[' ']'
	| direct_abstract_declarator '[' constant_expression ']'	{ free_tree($3); }
	| '(' ')'
	| '(' parameter_type_list ')'					{ list_free($2); }
	| direct_abstract_declarator '(' ')'
	| direct_abstract_declarator '(' parameter_type_list ')'	{ list_free($3); }
	;

initializer
	: assignment_expression		{ $$ = $1; }
	| '{' initializer_list '}'	{ $$ = new_initializer_list($2); }
	| '{' initializer_list ',' '}'	{ $$ = new_initializer_list($2); }
	;

initializer_list
	: initializer				{ $$ = list_new(); list_push($$, $1); }
	| initializer_list ',' initializer	{ $$ = $1; list_push($$, $3); }
	;

statement
	: labeled_statement
	| compound_statement
	| expression_statement
	| selection_statement
	| iteration_statement
	| jump_statement
	;

labeled_statement
	: IDENTIFIER ':' statement			{ free($1); free_tree($3); $$ = NULL; NOT_SUPPORTED("labels"); }
	| CASE constant_expression ':' statement	{ free_tree($2); free_tree($4); $$ = NULL; NOT_SUPPORTED("case"); }
	| DEFAULT ':' statement				{ free_tree($3); $$ = NULL; NOT_SUPPORTED("default"); }
	;

compound_statement
	: '{' '}'					{ $$ = new_compound_statement(list_new()); }
	| '{' statement_list '}'			{ $$ = new_compound_statement($2); }
	| '{' declaration_list '}'			{ $$ = new_compound_statement($2); }
	| '{' declaration_list statement_list '}'	{ list_append($2, $3); $$ = new_compound_statement($2); }
	;

declaration_list
	: declaration			{ $$ = list_new(); list_push($$, $1); }
	| declaration_list declaration	{ $$ = $1; list_push($$, $2); }
	;

/* list_push skips NULL, so an empty statement ; adds nothing */
statement_list
	: statement			{ $$ = list_new(); list_push($$, $1); }
	| statement_list statement	{ $$ = $1; list_push($$, $2); }
	;

/* an expression used as a statement is the expression itself */
expression_statement
	: ';'			{ $$ = NULL; }
	| expression ';'	{ $$ = $1; }
	;

selection_statement
	: IF '(' expression ')' statement			{ $$ = new_if_statement($3, $5, NULL); }
	| IF '(' expression ')' statement ELSE statement	{ $$ = new_if_statement($3, $5, $7); }
	| SWITCH '(' expression ')' statement			{ free_tree($3); free_tree($5); $$ = NULL; NOT_SUPPORTED("switch"); }
	;

iteration_statement
	: WHILE '(' expression ')' statement						{ $$ = new_while_statement($3, $5); }
	| DO statement WHILE '(' expression ')' ';'					{ free_tree($2); free_tree($5); $$ = NULL; NOT_SUPPORTED("do-while"); }
	| FOR '(' expression_statement expression_statement ')' statement		{ $$ = new_for_statement($3, $4, NULL, $6); }
	| FOR '(' expression_statement expression_statement expression ')' statement	{ $$ = new_for_statement($3, $4, $5, $7); }
	;

jump_statement
	: GOTO IDENTIFIER ';'		{ free($2); $$ = NULL; NOT_SUPPORTED("goto"); }
	| CONTINUE ';'			{ $$ = NULL; NOT_SUPPORTED("continue"); }
	| BREAK ';'			{ $$ = NULL; NOT_SUPPORTED("break"); }
	| RETURN ';'			{ $$ = new_return_statement(NULL); }
	| RETURN expression ';'		{ $$ = new_return_statement($2); }
	;

/* left-recursive: the first rule runs once, for the first declaration in the file.
 * root keeps the pointer to the list, so it sees every declaration pushed after it */
translation_unit
	: external_declaration				{ $$ = list_new(); list_push($$, $1); root = new_translation_unit($$); }
	| translation_unit external_declaration		{ $$ = $1; list_push($$, $2); }
	;

external_declaration
	: function_definition 	{ $$ = $1; }
	| declaration		{ $$ = $1; }
	;

function_definition
	: declaration_specifiers declarator declaration_list compound_statement	{ list_free($1); free_tree($2); list_free($3); free_tree($4); $$ = NULL; NOT_SUPPORTED("K&R parameter declarations"); }
	| declaration_specifiers declarator compound_statement			{ $$ = new_function_definition($1, $2, $3); }
	| declarator declaration_list compound_statement			{ free_tree($1); list_free($2); free_tree($3); $$ = NULL; NOT_SUPPORTED("K&R parameter declarations"); }
	| declarator compound_statement						{ $$ = new_function_definition(list_new(), $1, $2); }
	;

%%
extern FILE *yyin;

void yyerror(const char *s) { fprintf(stderr, "error: %s\n", s); }

/* every file bomi writes goes in this folder. CMake sets it to <build dir>/compiled
 * (e.g. cmake-build-debug/compiled), wherever bomi runs from; built by hand it is
 * compiled/ in the current directory */
#ifndef COMPILED_DIR
#define COMPILED_DIR "compiled"
#endif

/* tests/input.c + ".ll" -> compiled/input.ll  (no file: compiled/out.ll) */
static void output_path(const char *src, const char *ext, char *out, size_t n) {
	const char *base = src ? strrchr(src, '/') : NULL;
	base = base ? base + 1 : (src ? src : "out");

	const char *dot = strrchr(base, '.');
	int len = (dot && dot != base) ? (int)(dot - base) : (int)strlen(base);

	snprintf(out, n, "%s/%.*s%s", COMPILED_DIR, len, base, ext);
}

/* create compiled/ if it is not there yet */
static void make_compiled_dir(void) {
	if (mkdir(COMPILED_DIR, 0755) != 0 && errno != EEXIST) {
		perror(COMPILED_DIR);
		exit(1);
	}
}

static FILE *open_output(const char *path) {
	FILE *f = fopen(path, "w");
	if (!f) { perror(path); exit(1); }
	return f;
}

/* bomi [file.c]
 *   compiled/<name>.ast   the AST (node tree)    <name> is file.c without its
 *   compiled/<name>.ll    the LLVM IR            extension; compiled/ is
 *   compiled/<name>.s     the ARM64 assembly     COMPILED_DIR (see above)
 *   console             errors, and the files written
 *
 *   bomi tests/input.c && clang compiled/input.s -o input && ./input */
int main(int argc, char **argv) {
	const char *path = argc > 1 ? argv[1] : NULL;

	make_compiled_dir();

	char ast_path[1024], ll_path[1024], s_path[1024];
	output_path(path, ".ast", ast_path, sizeof ast_path);
	output_path(path, ".ll",  ll_path,  sizeof ll_path);
	output_path(path, ".s",   s_path,   sizeof s_path);

	/* a failed run must not leave the last run's files behind */
	remove(ast_path);
	remove(ll_path);
	remove(s_path);

    if (path) {
            yyin = fopen(path, "r");
            if (!yyin) { perror(path); return 1; }
        }
        int rc = yyparse();
        if (rc != 0) { free_tree(root); return rc; }

	/* written before lowering, so it is there even when lowering fails */
	FILE *ast = open_output(ast_path);
	print_tree(root, ast);
	fclose(ast);
	printf("%s\n", ast_path);

	Symbol* symbols = analyze_program(root);

	p = lower_program(root);

	FILE *ll = open_output(ll_path);
	ir_print(p, ll);
	fclose(ll);
	printf("%s\n", ll_path);

	FILE *s = open_output(s_path);
	codegen_arm64(p, s);
	fclose(s);
	printf("%s\n", s_path);

        free_tree(root);
        free_symbols(symbols);

        ir_program_free(p);

    return rc;
}
