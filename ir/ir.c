#include  "ir/ir.h"
#include  <stdlib.h>
#include <string.h>

#define ALLOCATE_MEMORY_FOR_STRINGS(length, str) \
    do { \
        (str) = calloc( (length) + 1, sizeof(char)); \
        if (!(str)) { printf("Calloc failed at line %d in file: %s", __LINE__, __FILE__); exit(1); } \
    } while (0)

#define CHECK_ALLOC(ptr) \
      do { if (!(ptr)) { fprintf(stderr, "Calloc failed at line %d in file: %s\n", __LINE__, __FILE__); exit(1); } } while (0)

IrProgram* ir_program_new(void) {
    IrProgram* p = calloc(1, sizeof(IrProgram));
    CHECK_ALLOC(p);

    return p;
}

IrFunc* ir_func_new(IrProgram* p, const char* name, IrType ret_type) {
    IrFunc* f = calloc(1, sizeof(IrFunc));
    CHECK_ALLOC(f);

    size_t len = strlen(name);
    ALLOCATE_MEMORY_FOR_STRINGS(len, f->name);
    strcpy(f->name, name);
    f->type = ret_type;

    if (!p->head) {
        p->head = f;
    } else {
        p->tail->next = f;
    }

    p->tail = f;

    return f;
}

IrBlock* ir_block_new(IrFunc* f, const char* label) {
    IrBlock* b = calloc(1, sizeof(IrBlock));
    CHECK_ALLOC(b);

    size_t len = strlen(label);
    ALLOCATE_MEMORY_FOR_STRINGS(len, b->label);
    strcpy(b->label, label);

    if (!f->head) {
        f->head = b;
    } else {
        f->tail->next = b;
    }

    f->tail = b;

    return b;
}

int ir_block_terminated(const IrBlock* b) {
    if (!b || !b->tail) return 0;

    IrOp op = b->tail->op;
    return op == IR_RET || op == IR_BR || op == IR_CONDBR;
}

Operand ir_imm(long value) {
    Operand op = {
        .kind = OPD_IMM,
        .imm = value,
        .type = IR_I32
    };

    return op;
}

Operand ir_none(void) {
    Operand op = {
        .kind = OPD_NONE,
        .type = IR_VOID
    };

    return op;
}

Operand ir_vreg(int vreg_next, IrType type) {
    Operand op = {
        .kind = OPD_VREG,
        .vreg = vreg_next,
        .type = type
    };

    return op;
}

/* The next parameter of f, the value the caller passed: %v0, then %v1, ...
 * They must come before any instruction, so that parameter I is always %vI. */
Operand ir_param(IrFunc* f, IrType type, const char* name) {
    if (!f) {
        printf("Invalid function\n");
        exit(1);
    }

    if (f->next_vreg != f->nparams) {
        printf("ir_param: the parameters of '%s' must come before its first instruction\n", f->name);
        exit(1);
    }

    f->params = realloc(f->params, sizeof(IrParams) * ++f->nparams);
    CHECK_ALLOC(f->params);

    IrParams* param = &f->params[f->nparams - 1];
    param->type = type;

    size_t len = strlen(name);
    ALLOCATE_MEMORY_FOR_STRINGS(len, param->name);
    strcpy(param->name, name);

    return ir_vreg(f->next_vreg++, type);
}

/* Allocates a whole instruction of size bytes, sets its header (op, type, dest)
 * and appends it to b. The caller fills in the fields of its own struct. */
static void* ir_instr_append(IrBlock* b, IrOp op, IrType type, int dest, size_t size) {
    IrInstr* instr = calloc(1, size);
    CHECK_ALLOC(instr);

    instr->op = op;
    instr->type = type;
    instr->dest = dest;

    if (!b->head) {
        b->head = instr;
    } else {
        b->tail->next = instr;
    }

    b->tail = instr;

    return instr;
}

Operand ir_binop(IrFunc* f, IrBlock* b, IrOp op, Operand l, Operand r) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    if (op < IR_ADD || op > IR_SHR) {
        printf("ir_binop: op %d is not a binary operation\n", op);
        exit(1);
    }

    IrBinopInstr* instr = ir_instr_append(b, op, l.type, f->next_vreg++, sizeof *instr);
    instr->lhs = l;
    instr->rhs = r;

    return ir_vreg(instr->base.dest, l.type);
}

void ir_ret(IrBlock* b, Operand v) {
    if (!b) {
        printf("Invalid block\n");
        exit(1);
    }

    IrRetInstr* instr = ir_instr_append(b, IR_RET, v.type, -1, sizeof *instr);
    instr->value = v;
}

/* %vN = alloca <type>  -> returns %vN, a pointer to a fresh stack slot
 * type is what goes IN the slot (i32 for int x, ptr for int *p);
 * %vN itself is always a ptr: the slot's address */
Operand ir_alloca(IrFunc* f, IrBlock* b, IrType type) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    IrAllocaInstr* instr = ir_instr_append(b, IR_ALLOCA, IR_PTR, f->next_vreg++, sizeof *instr);
    instr->allocated = type;

    return ir_vreg(instr->base.dest, IR_PTR);
}

/* %vN = load i32, ptr addr  -> returns %vN, the value stored at addr */
Operand ir_load(IrFunc* f, IrBlock* b, Operand addr, IrType type) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    if (addr.kind != OPD_VREG) {
        printf("ir_load: address must be a vreg from ir_alloca\n");
        exit(1);
    }

    IrLoadInstr* instr = ir_instr_append(b, IR_LOAD, type, f->next_vreg++, sizeof *instr);
    instr->addr = addr;

    return ir_vreg(instr->base.dest, type);
}

/* store i32 value, ptr addr  -> no result */
void ir_store(IrBlock* b, Operand value, Operand addr) {
    if (!b) {
        printf("Invalid block\n");
        exit(1);
    }

    if (value.kind == OPD_NONE) {
        printf("ir_store: value is missing\n");
        exit(1);
    }

    if (addr.kind != OPD_VREG) {
        printf("ir_store: address must be a vreg from ir_alloca\n");
        exit(1);
    }

    IrStoreInstr* instr = ir_instr_append(b, IR_STORE, value.type, -1, sizeof *instr);
    instr->value = value;
    instr->addr = addr;
}

/* %vN = icmp <cond> i32 l, r  -> returns %vN, an i1: 1 if true, 0 if false */
Operand ir_icmp(IrFunc* f, IrBlock* b, IrOp op, Operand l, Operand r) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    if (op < IR_ICMP_EQ || op > IR_ICMP_SGE) {
        printf("ir_icmp: op %d is not a comparison\n", op);
        exit(1);
    }

    IrBinopInstr* instr = ir_instr_append(b, op, IR_I1, f->next_vreg++, sizeof *instr);
    instr->lhs = l;
    instr->rhs = r;

    return ir_vreg(instr->base.dest, IR_I1);
}

/* %vN = zext i1 v to i32  -> returns %vN, the int 0 or 1 */
Operand ir_zext(IrFunc* f, IrBlock* b, Operand v) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    if (v.kind != OPD_VREG) {
        printf("ir_zext: value must be a vreg from ir_icmp\n");
        exit(1);
    }

    IrCastInstr* instr = ir_instr_append(b, IR_ZEXT, IR_I32, f->next_vreg++,sizeof *instr);
    instr->value = v;

    return ir_vreg(instr->base.dest, IR_I32);
}

/* br label %target */
void ir_br(IrBlock* b, IrBlock* target) {
    if (!b || !target) {
        printf("Invalid block\n");
        exit(1);
    }

    IrBrInstr* instr = ir_instr_append(b, IR_BR, IR_VOID, -1, sizeof *instr);
    instr->target = target;
}

/* br i1 cond, label %if_true, label %if_false */
void ir_condbr(IrBlock* b, Operand cond, IrBlock* if_true, IrBlock* if_false)
{
    if (!b || !if_true || !if_false) {
        printf("Invalid block\n");
        exit(1);
    }

    if (cond.kind != OPD_VREG) {
        printf("ir_condbr: condition must be an i1 vreg from ir_icmp\n");
        exit(1);
    }

    IrCondBrInstr* instr = ir_instr_append(b, IR_CONDBR, IR_VOID, -1, sizeof *instr);
    instr->cond = cond;
    instr->if_true = if_true;
    instr->if_false = if_false;
}

/* %vN = call i32 @callee(i32 a, ...)  or  call void @callee(...)  -> returns %vN, or none for void */
Operand ir_call(IrFunc* f, IrBlock* b, IrType type, const char* callee, Operand* args, int nargs) {
    if (!f || !b) {
        printf("Invalid function or block\n");
        exit(1);
    }

    if (!callee) {
        printf("ir_call: the callee is missing\n");
        exit(1);
    }

    // for now
    if (type != IR_I32 && type != IR_VOID) {
        printf("ir_call: '%s' must return i32 or void\n", callee);
        exit(1);
    }

    if (nargs < 0 || (nargs > 0 && !args)) {
        printf("ir_call: invalid arguments for '%s'\n", callee);
        exit(1);
    }

    int dest = type == IR_VOID ? -1 : f->next_vreg++;

    IrCallInstr* instr = ir_instr_append(b, IR_CALL, type, dest, sizeof *instr);

    size_t len = strlen(callee);
    ALLOCATE_MEMORY_FOR_STRINGS(len, instr->callee);
    strcpy(instr->callee, callee);

    if (nargs > 0) {
        instr->args = malloc(nargs * sizeof(Operand));
        CHECK_ALLOC(instr->args);
        memcpy(instr->args, args, nargs * sizeof(Operand));
    }

    instr->nargs = nargs;

    return dest == -1 ? ir_none() : ir_vreg(dest, type);
}

static const char* ir_op_to_string(IrOp op) {
    switch (op) {
        case IR_ADD:  return "add";
        case IR_SUB:  return "sub";
        case IR_MUL:  return "mul";
        case IR_SDIV: return "sdiv";
        case IR_SREM: return "srem";
        case IR_AND:  return "and";
        case IR_OR:   return "or";
        case IR_XOR:  return "xor";
        case IR_SHL:  return "shl";
        case IR_SHR:  return "ashr";   /* signed int: arithmetic shift */
        case IR_RET:  return "ret";
        case IR_ICMP_EQ:  return "icmp eq";
        case IR_ICMP_NE:  return "icmp ne";
        case IR_ICMP_SLT: return "icmp slt";
        case IR_ICMP_SGT: return "icmp sgt";
        case IR_ICMP_SLE: return "icmp sle";
        case IR_ICMP_SGE: return "icmp sge";
        case IR_ZEXT:     return "zext";
        default:      return "unknown";
    }
}

static const char* ir_type_to_string(IrType t) {
    switch (t) {
        case IR_VOID: return "void";
        case IR_I32:  return "i32";
        case IR_I1:   return "i1";
        case IR_PTR:  return "ptr";
        default:      return "unknown";
    }
}

static void ir_print_operand(Operand op, FILE* out) {
    switch (op.kind) {
        case OPD_IMM:
            fprintf(out, "%ld", op.imm);
            break;

        case OPD_VREG:
            fprintf(out, "%%v%d", op.vreg);
            break;

        case OPD_NONE:
            break;
    }
}

void ir_print(const IrProgram* p, FILE* out) {
    if (!p || !out) return;

    for (const IrFunc* f = p->head; f; f = f->next) {
        const char* ret_ty = ir_type_to_string(f->type);

        fprintf(out, "define %s @%s(", ret_ty, f->name);

        for (int i = 0; i < f->nparams; i++) {
            if (i > 0) fprintf(out, ", ");
            fprintf(out, "%s %%v%d", ir_type_to_string(f->params[i].type), i);
        }

        fprintf(out, ") {\n");

        for (const IrBlock* b = f->head; b; b = b->next) {
            fprintf(out, "%s:\n", b->label);

            for (const IrInstr* instr = b->head;
                 instr;
                 instr = instr->next) {

                const char* ty = ir_type_to_string(instr->type);

                switch (instr->op) {
                    case IR_ADD: case IR_SUB: case IR_MUL: case IR_SDIV: case IR_SREM:
                    case IR_AND: case IR_OR:  case IR_XOR: case IR_SHL:  case IR_SHR: {
                        const IrBinopInstr* binop = container_of(instr, IrBinopInstr, base);
                        fprintf(out, "  %%v%d = %s %s ",
                                instr->dest,
                                ir_op_to_string(instr->op),
                                ty);
                        ir_print_operand(binop->lhs, out);
                        fprintf(out, ", ");
                        ir_print_operand(binop->rhs, out);
                        break;
                    }

                    case IR_RET: {
                        const IrRetInstr* ret = container_of(instr, IrRetInstr, base);
                        if (ret->value.kind == OPD_NONE) {
                            fprintf(out, "  ret %s", ty);       /* void: ir_none() has type void */
                        } else {
                            fprintf(out, "  ret %s ", ty);
                            ir_print_operand(ret->value, out);
                        }
                        break;
                    }

                    case IR_ALLOCA: {
                        const IrAllocaInstr* slot = container_of(instr, IrAllocaInstr, base);
                        fprintf(out, "  %%v%d = alloca %s",
                                instr->dest,
                                ir_type_to_string(slot->allocated));
                        break;
                    }

                    case IR_LOAD: {
                        const IrLoadInstr* load = container_of(instr, IrLoadInstr, base);
                        fprintf(out, "  %%v%d = load %s, %s ", instr->dest, ty,
                                ir_type_to_string(load->addr.type));
                        ir_print_operand(load->addr, out);
                        break;
                    }

                    case IR_STORE: {
                        const IrStoreInstr* store = container_of(instr, IrStoreInstr, base);
                        fprintf(out, "  store %s ", ty);
                        ir_print_operand(store->value, out);
                        fprintf(out, ", %s ", ir_type_to_string(store->addr.type));
                        ir_print_operand(store->addr, out);
                        break;
                    }

                    case IR_ICMP_EQ:  case IR_ICMP_NE:
                    case IR_ICMP_SLT: case IR_ICMP_SGT:
                    case IR_ICMP_SLE: case IR_ICMP_SGE: {
                        const IrBinopInstr* cmp = container_of(instr, IrBinopInstr, base);

                        /* the instruction's type is the result (i1); the operands have their own */
                        fprintf(out, "  %%v%d = %s %s ", instr->dest, ir_op_to_string(instr->op),
                                ir_type_to_string(cmp->lhs.type));
                        ir_print_operand(cmp->lhs, out);
                        fprintf(out, ", ");
                        ir_print_operand(cmp->rhs, out);
                        break;
                    }

                    case IR_ZEXT: {
                        const IrCastInstr* zext = container_of(instr, IrCastInstr, base);
                        fprintf(out, "  %%v%d = zext %s ", instr->dest, ir_type_to_string(zext->value.type));
                        ir_print_operand(zext->value, out);
                        fprintf(out, " to %s", ty);
                        break;
                    }

                    case IR_BR: {
                        const IrBrInstr* br = container_of(instr, IrBrInstr, base);
                        fprintf(out, "  br label %%%s", br->target->label);
                        break;
                    }

                    case IR_CONDBR: {
                        const IrCondBrInstr* br = container_of(instr, IrCondBrInstr, base);
                        fprintf(out, "  br %s ", ir_type_to_string(br->cond.type));
                        ir_print_operand(br->cond, out);
                        fprintf(out, ", label %%%s, label %%%s", br->if_true->label,
                    br->if_false->label);
                        break;
                    }

                    case IR_CALL: {
                        const IrCallInstr* call = container_of(instr, IrCallInstr, base);

                        /* a void call has no result, so it gets no name */
                        if (instr->dest >= 0) {
                            fprintf(out, "  %%v%d = ", instr->dest);
                        } else {
                            fprintf(out, "  ");
                        }

                        fprintf(out, "call %s @%s(", ty, call->callee);

                        for (int i = 0; i < call->nargs; i++) {
                            if (i > 0) fprintf(out, ", ");
                            fprintf(out, "%s ", ir_type_to_string(call->args[i].type));
                            ir_print_operand(call->args[i], out);
                        }

                        fprintf(out, ")");
                        break;
                    }

                }

                fprintf(out, "\n");
            }
        }

        fprintf(out, "}\n\n");
    }
}

void ir_program_free(IrProgram* p) {
    if (!p) return;

    IrFunc* f = p->head;

    while (f) {
        IrFunc* next_f = f->next;

        IrBlock* b = f->head;

        while (b) {
            IrBlock* next_b = b->next;

            IrInstr* instr = b->head;

            while (instr) {
                IrInstr* next_instr = instr->next;

                /* ir_call made its own copies of the name and the args */
                if (instr->op == IR_CALL) {
                    IrCallInstr* call = container_of(instr, IrCallInstr, base);
                    free(call->callee);
                    free(call->args);
                }

                free(instr);

                instr = next_instr;
            }

            free(b->label);
            free(b);

            b = next_b;
        }

        free(f->name);
        free(f);

        f = next_f;
    }

    free(p);
}