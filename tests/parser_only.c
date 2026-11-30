//
// Stand-ins for lowering and codegen, for the bomi_parser target.
//
// bomi_parser builds only the front end (lexer, parser, AST, lists), so it
// builds and runs while ir/lower.c is still being moved to the new AST.
// It writes compiled/<name>.ast like bomi; the .ll and .s files stay empty.
//

#include "ir/lower.h"
#include "ir/ir.h"
#include "backend/codegen.h"

IrProgram* lower_program(const Node* root) {
    (void)root;
    fprintf(stderr, "bomi_parser: front end only, no IR or assembly\n");
    return NULL;
}

void ir_print(const IrProgram* p, FILE* out) {
    (void)p;
    (void)out;
}

void codegen_arm64(const IrProgram* p, FILE* out) {
    (void)p;
    (void)out;
}

void ir_program_free(IrProgram* p) {
    (void)p;
}
