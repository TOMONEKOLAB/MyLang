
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

/**
 * @brief コンパイラのセット
 *
 * @param compiler The current compiler.
 */
void cs_set_current_compiler(CS_Compiler *compiler) {
    current_compiler = compiler;
}

/**
 * @brief 現在のコンパイラの取得

 * @return コンパイラ
 */
CS_Compiler* cs_get_current_compiler() {
    return current_compiler;
}

/**
 * @brief 宣言文のリストに、新しい宣言を追加する
 *
 * @param decl_list 宣言文のリスト
 * @param decl 新しい宣言
 * @return list に新しい宣言を追加したリスト
 */
DeclarationList* cs_chain_declaration(DeclarationList* decl_list, Declaration* decl) {
    DeclarationList* p;    
    DeclarationList* list = cs_create_declaration_list(decl);
    if (decl_list == NULL) return list;
    for (p = decl_list; p->next; p = p->next);
    p->next = list;
    return decl_list;
}

/**
 * @brief 文のリストに、新しい文を追加する
 *
 * @param stmt_list 文のリスト
 * @param stmt 新しい文
 * @return list に新しい文を追加したリスト
 */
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


/**
 * @brief 関数宣言文のリストに、新しい文を追加する
 *
 * @param func_list 関数宣言文のリスト
 * @param func 新しい関数宣言文
 * @return list に新しい関数宣言文を追加したリスト
 */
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

/**
 * @brief 変数名から変数を探す
 *
 * @param list 探索する宣言リスト
 * @param name 探索する変数名
 * @return 見つかった場合は宣言、見つからなければNULL
 */
static Declaration* search_decls_from_list(DeclarationList* list, const char* name) {
    for(; list; list = list->next) {
        if (!strcmp(list->decl->name, name)) {
            return list->decl;
        }
    }
    return NULL;
}


/**
 * @brief ブロックスコープ内で宣言を探す
 *
 * @param name 探索する宣言名
 * @return 見つかった場合は宣言、見つからなければNULL
 *
 * @details
 *    現在のブロックスコープから宣言を探す．
 *    内部→外部の順に探し，見つからなければNULLを返す．
 */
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

/**
 * @brief 新しいブロックスコープに入る
 *
 * この関数は新しいブロックスコープを作成し、それを現在のブロックスコープとして設定します。
 * 関数やループなどのブロックに入る際に、現在のブロックスコープを追跡するために使用されます。
 */
void cs_enter_block_scope() {
    BlockScope *b = (BlockScope*)cs_malloc(sizeof(BlockScope));
    b->decls = NULL;
    b->next = block_stack;
    block_stack = b;
}

/**
 * @brief 現在のブロックスコープを離れる
 *
 * この関数は現在のブロックスコープを離れ、前のブロックスコープに戻ります。
 * ブロックスコープを離れると、local_decl_listもNULLにします。
 */
void cs_leave_block_scope() {
    if (block_stack) {
        BlockScope *p = block_stack;
        block_stack = block_stack->next;
        p->decls = NULL;
        p->next = NULL;
    }
}

/**
 * @brief 現在のブロックスコープに宣言を追加する
 *
 * この関数は現在のブロックスコープに宣言を追加し、
 * 実行時のローカルストレージのためにグローバルなローカルインデックスを割り当てます。
 *
 * また、シリアライズのためにローカル宣言リストにも宣言を記録します。
 *
 * @param decl 追加する宣言
 */
void cs_add_decl_to_current_block(Declaration* decl) {
    if (block_stack == NULL) return;
    decl->scope_level = cs_current_scope_level();
    /* assign a global local index for runtime local storage */
    decl->index = local_counter++;
    block_stack->decls = cs_chain_declaration(block_stack->decls, decl);
    /* also record in local decl list for serialization */
    local_decl_list = cs_chain_declaration(local_decl_list, decl);
}

/**
 * @brief 現在のブロックスコープ内のローカル宣言リストを取得
 *
 * この関数は現在のブロックスコープ内のローカル宣言リストを取得します。
 * @return ローカル宣言リスト
 */
DeclarationList* cs_get_local_decl_list() {
    return local_decl_list;
}

/**
 * @brief 現在のブロックスコープの深さを取得
 *
 * この関数は現在のブロックスコープの深さを取得します。
 * 深さは、globalを0、first nested blockを1、...と考えます。
 *
 * @return 現在のブロックスコープの深さ
 * @details 0ではglobal、1では最初のネストされたブロック，2ではまたその内側のブロック...といったように続く
 */
int cs_current_scope_level() {
    int level = 0;
    BlockScope *p = block_stack;
    while (p) {
        level++;
        p = p->next;
    }
    return level;
}

/**
 * @brief 変数名からグローバル変数で宣言されている変数を探す
 *
 * @param name 探索する宣言名
 * @return 見つかった場合は宣言、見つからなければNULL
 */
Declaration* cs_search_decl_global(const char* name) {
    CS_Compiler* compiler = cs_get_current_compiler();
    return search_decls_from_list(compiler->decl_list, name);
}

/**
 * @brief 宣言文のリストから関数宣言を探す
 *
 * @param list 探索する宣言リスト
 * @param name 探索する関数名
 * @return 見つかった場合は関数宣言、見つからなければNULL
 */
static FunctionDeclaration* search_function_from_list(FunctionDeclarationList* list, const char* name) {
    for (;list; list = list->next) {
        if (!strcmp(list->func->name, name)) {
            return list->func;
        }
    }
    return NULL;
}

/**
 * @brief 関数宣言のリストから関数宣言を探す
 *
 * @param name 探索する関数名
 * @return 見つかった場合は関数宣言、見つからなければNULL
 *
 * @details
 *    cs_search_function では、現在のブロックスコープ内の
 *    関数宣言リストから、指定された名前を持つ関数宣言を
 *    探索します．
 *    見つかった場合は関数宣言を返し、見つからなければNULLを
 *    返します．
 */
FunctionDeclaration* cs_search_function(const char* name) {
    CS_Compiler* compiler = cs_get_current_compiler();
    return search_function_from_list(compiler->func_list, name);
}