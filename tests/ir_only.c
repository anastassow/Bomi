//
// Stand-in for codegen, for the bomi_ir target.
//
// bomi_ir builds the front end and the IR (lexer, parser, AST, lists, lowering,
// IR), so it shows the AST and the IR while the ARM64 backend is still being
// moved to the new IR. It writes compiled/<name>.ast and compiled/<name>.ll
// like bomi; the .s file stays empty.
//

#include "ir/ir.h"
#include "backend/codegen.h"

void codegen_arm64(const IrProgram* p, FILE* out) {
    (void)p;
    (void)out;
    fprintf(stderr, "bomi_ir: front end and IR only, no assembly\n");
}
