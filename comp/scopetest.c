#include <stdio.h>
#include <stdlib.h>

#include "csua.h"
#include "visitor.h"

int main(void) {
    CS_Compiler* compiler = CS_create_compiler();
    if (compiler == NULL) {
        fprintf(stderr, "cannot create compiler\n");
        return 1;
    }

    FILE *fin = fopen("tests/scope.cs", "r");
    if (fin == NULL) {
        fprintf(stderr, "cannot open file tests/scope.cs\n");
        CS_delete_compiler(compiler);
        return 1;
    }

    if (!CS_compile(compiler, fin)) {
        fprintf(stderr, "compile failed (semantic errors?)\n");
        fclose(fin);
        CS_delete_compiler(compiler);
        return 1;
    }
    fclose(fin);

    Visitor* tv = create_treeview_visitor();
    if (tv == NULL) {
        fprintf(stderr, "cannot create tree view visitor\n");
        CS_delete_compiler(compiler);
        return 1;
    }

    StatementList* sl = compiler->stmt_list;
    while (sl) {
        traverse_stmt(sl->stmt, tv);
        sl = sl->next;
    }

    delete_visitor(tv);
    CS_delete_compiler(compiler);
    return 0;
}
