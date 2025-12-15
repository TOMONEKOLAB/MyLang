
#include <stdio.h>
#include <string.h>
#include "csua.h"

static CS_Compiler *current_compiler = NULL;

typedef struct BlockScope_tag {
    DeclarationList *decls;
    struct BlockScope_tag *next;
} BlockScope;

static BlockScope *block_stack = NULL;
static DeclarationList *local_decl_list = NULL;
static int local_counter = 0;

void cs_set_current_compiler(CS_Compiler *compiler) {
    current_compiler = compiler;
}

CS_Compiler* cs_get_current_compiler() {
    return current_compiler;
}

DeclarationList* cs_chain_declaration(DeclarationList* decl_list, Declaration* decl) {
    DeclarationList* p;    
    DeclarationList* list = cs_create_declaration_list(decl);
    if (decl_list == NULL) return list;
    for (p = decl_list; p->next; p = p->next);
    p->next = list;
    return decl_list;
}

StatementList* cs_chain_statement_list(StatementList* stmt_list, Statement* stmt) {
    StatementList* p = NULL;
    StatementList* nstmt_list = cs_create_statement_list(stmt);
    if (stmt_list == NULL) {
        return nstmt_list;
    }   
    for (p = stmt_list; p->next; p = p->next);
    p->next = nstmt_list;
    
    return stmt_list;
}


FunctionDeclarationList* cs_chain_function_declaration_list(FunctionDeclarationList* func_list, FunctionDeclaration* func) {
    FunctionDeclarationList* p = NULL;
    FunctionDeclarationList* nfunc_list = cs_create_function_declaration_list(func);
    if (func_list == NULL) {
        return nfunc_list;
    }
    for (p = func_list; p->next; p = p->next);
    p->next = nfunc_list;
    return func_list;
}



static Declaration* search_decls_from_list(DeclarationList* list, const char* name) {
    for(; list; list = list->next) {
        if (!strcmp(list->decl->name, name)) {
            return list->decl;
        }
    }
    return NULL;
}
// search from a block temporary
Declaration* cs_search_decl_in_block(const char* name) {
    BlockScope *p = block_stack;
    while (p) {
        for (DeclarationList* dl = p->decls; dl; dl = dl->next) {
            if (dl->decl && !strcmp(dl->decl->name, name)) return dl->decl;
        }
        p = p->next;
    }
    return NULL;
}

void cs_enter_block_scope() {
    BlockScope *b = (BlockScope*)cs_malloc(sizeof(BlockScope));
    b->decls = NULL;
    b->next = block_stack;
    block_stack = b;
}

void cs_leave_block_scope() {
    if (block_stack) {
        BlockScope *p = block_stack;
        block_stack = block_stack->next;
        p->decls = NULL;
        p->next = NULL;
    }
}

void cs_add_decl_to_current_block(Declaration* decl) {
    if (block_stack == NULL) return;
    decl->scope_level = cs_current_scope_level();
    /* assign a global local index for runtime local storage */
    decl->index = local_counter++;
    block_stack->decls = cs_chain_declaration(block_stack->decls, decl);
    /* also record in local decl list for serialization */
    local_decl_list = cs_chain_declaration(local_decl_list, decl);
}

DeclarationList* cs_get_local_decl_list() {
    return local_decl_list;
}

int cs_current_scope_level() {
    int level = 0;
    BlockScope *p = block_stack;
    while (p) {
        level++;
        p = p->next;
    }
    return level; /* 0 for global, 1 for first nested block, ... */
}

Declaration* cs_search_decl_global(const char* name) {
    CS_Compiler* compiler = cs_get_current_compiler();
    return search_decls_from_list(compiler->decl_list, name);
}

static FunctionDeclaration* search_function_from_list(FunctionDeclarationList* list, const char* name) {
    for (;list; list = list->next) {
       if (!strcmp(list->func->name, name)) {
           return list->func;
       }
    }
    return NULL;
}

FunctionDeclaration* cs_search_function(const char* name) {
    CS_Compiler* compiler = cs_get_current_compiler();
    return search_function_from_list(compiler->func_list, name);
}