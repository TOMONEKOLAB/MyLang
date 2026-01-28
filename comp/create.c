#include <stdio.h>
#include <string.h>
#include "csua.h"
#include "../memory/MEM.h"

static MEM_Storage storage = NULL;
static CS_Compiler* compiler = NULL;

static int *linenum = NULL;

/* for debug */
extern int current_line; // 現在の行番号

/**
 * @brief メモリストレージを初期化
 *
 * ストレージが初期化されていなければ，ストレージを開き，行番号のポインタを設定する．
 *
 * @note この関数はcs_mallocでストレージを初期化するために使用される．
 */
static void init_storage() {
    if (storage == NULL) { 
#ifdef STORAGE                
        storage = MEM_open_storage(0);
        printf("init_storage\n");
        linenum = &current_line;
        
#else
        storage = cs_get_current_compiler()->storage;
        linenum = &cs_get_current_compiler()->current_line;
        
#endif
    }
}

/**
 * @brief メモリーを割り当てサイズsizeのメモリーを返す．
 *
 * cs_mallocは，ストレージを初期化し，初期化されていなければ，ストレージを開き，行番号のポインタを設定する．
 *
 * @param size メモリーのサイズ
 * @return メモリーのポインタ
 */
void* cs_malloc(size_t size) {
    init_storage();
    return MEM_storage_malloc(storage, size);
}

/**
 * @brief 式の作成
 *
 * cs_create_expressionは，メモリーを割り当てサイズsizeof(Expression)のメモリーを返す．
 * そのメモリーには，式の種類(kind)と型(type)と行番号(line_number)が設定される．
 *  ストレージが初期化されていなければ，ストレージを開き，行番号のポインタを設定する．
 *
 * @param kind 式の種類
 * @return 式のポインタ
 */
static Expression* cs_create_expression(ExpressionKind ekind) {
    Expression* expr = (Expression*)cs_malloc(sizeof(Expression));    
    expr->kind = ekind;
    expr->type = NULL;
    expr->line_number = *linenum;
    return expr;
}


/**
 * @brief int定数の 式 を作成
 *
 * @param v int型の定数
 * @return int定数の 式 のポインタ
 */
Expression* cs_create_int_expression(int v) {
    Expression* expr = cs_create_expression(INT_EXPRESSION);
    expr->u.int_value = v;
    return expr;
}


/**
 * @brief ストレージを閉じる
 *
 * delete_storageは，cs_mallocで開いたストレージを閉じる．
 * ストレージが開いていなければ，何もしない．
 */
void delete_storage() {
#ifdef STORAGE            
    if (storage != NULL) {
        MEM_dispose(storage);
    }
#endif            
}

/**
 * @brief 式のリストに，新しい式を追加する
 *
 * @param list 式のリスト
 * @param expr 新しい 式
 * @return listに新しい 式 を追加した 式 のリスト
 */
ExpressionList* cs_chain_expression_list(ExpressionList* list, Expression* expr) {
    ExpressionList* p = list;
    ExpressionList* nlist= (ExpressionList*)MEM_storage_malloc(storage, sizeof(ExpressionList));    
    nlist->next = NULL;
    nlist->expression = expr;    
    if (p != NULL) {
        while (p->next) p = p->next;
        p->next = nlist;
        return list;
    } 
    return nlist;
    
}

/**
 * @brief double型の定数の 式 を作成
 *
 * @param v double型の定数
 * @return double型の定数の 式 のポインタ
 */
Expression* cs_create_double_expression(double v) {
    Expression* expr = cs_create_expression(DOUBLE_EXPRESSION);
    expr->u.double_value = v;
    return expr;
}

/**
 * @brief boolean型の定数の 式 を作成
 *
 * @param v boolean型の定数
 * @return boolean型の定数の 式 のポインタ
 */
Expression* cs_create_boolean_expression(CS_Boolean v) {
    Expression* expr = cs_create_expression(BOOLEAN_EXPRESSION);
    expr->u.boolean_value = v;
    return expr;
}

/**
 * @brief 識別子の 式 を作成
 *
 * @param identifier 識別子の名前
 * @return 識別子の 式 のポインタ
 */
Expression* cs_create_identifier_expression(char* identifier) {
    Expression* expr = cs_create_expression(IDENTIFIER_EXPRESSION);
    expr->u.identifier.name = identifier;
    return expr;
}

/**
 * @brief 識別子をインクリメント/デクリメントする 式 を作成
 *
 * @param id_expr 識別子の 式
 * @param inc_dec インクリメント/デクリメントの種類
 * @return 識別子の 式 のポインタ
 */
Expression* cs_create_inc_dec_expression(Expression* id_expr, ExpressionKind inc_dec) {
    Expression* expr = cs_create_expression(inc_dec);
    expr->u.inc_dec = id_expr;
    return expr;
}

/**
 * @brief 関数呼び出し式の 式 を作成
 *
 * @param function 関数
 * @param args 引数のlist
 * @return 関数呼び出し式の 式 のポインタ
 */
Expression* cs_create_function_call_expression(Expression* function, ExpressionList* args) {
    Expression* expr = (Expression*)cs_malloc(sizeof(Expression));
    expr->kind = FUNCTION_CALL_EXPRESSION;
    expr->type = NULL;
    expr->line_number = get_current_line(); // もしあるなら
    expr->u.function_call_expression.function = function;
    expr->u.function_call_expression.argument = args;  // ここが重要
    return expr;
}

/**
 * @brief オペランドの 式（-） を作成する．
 *
 * @param operand オペランド
 * @return オペランドの 式 のポインタ
 */
Expression* cs_create_minus_expression(Expression* operand) {
    Expression* expr = cs_create_expression(MINUS_EXPRESSION);
    expr->u.minus_expression = operand;
    return expr;
}

/**
 * @brief オペランドの 式（!） を作成する．
 *
 * @param operand オペランド
 * @return オペランドの 式 のポインタ
 */
Expression* cs_create_logical_not_expression(Expression* operand) {
    Expression* expr = cs_create_expression(LOGICAL_NOT_EXPRESSION);
    expr->u.logical_not_expression = operand;
    return expr;
}

/**
 * @brief 二項演算子の 式 を作成
 *
 * @param kind 式の種類
 * @param left 左の 式
 * @param right 右の 式
 * @return 作成した二項演算子の 式
 */
Expression* cs_create_binary_expression(ExpressionKind kind, Expression* left, Expression* right) {
    Expression* expr = cs_create_expression(kind);
    expr->u.binary_expression.left = left;
    expr->u.binary_expression.right = right;
    return expr;   
}

/**
 * @brief 代入式 を作成
 *
 * @param left 左辺の 式
 * @param aope 代入演算子の種類
 * @param operand 右辺の 式
 * @return 作成した代入式の 式
 */
Expression* cs_create_assignment_expression(Expression *left, AssignmentOperator aope, Expression* operand) {
    Expression* expr = cs_create_expression(ASSIGN_EXPRESSION);
    expr->u.assignment_expression.aope = aope;
    expr->u.assignment_expression.left = left;
    expr->u.assignment_expression.right = operand;
    return expr;            
}

/**
 * @brief キャスト式の 式 を作成
 *
 * @param ctype キャストの種類
 * @param operand キャストする式
 * @return 作成したキャスト式の 式
 */
Expression* cs_create_cast_expression(CS_CastType ctype, Expression* operand) {
    Expression* expr = cs_create_expression(CAST_EXPRESSION);
    expr->u.cast_expression.ctype = ctype;
    expr->u.cast_expression.expr = operand;
    return expr;
}

/**
 * @brief 変数名の文字列を作成
 *
 * @param str 変数名の文字列
 * @return 変数名の文字列
 */
char* cs_create_identifier(const char* str) {
    char* new_char;
    new_char = (char*)cs_malloc(strlen(str) + 1);
    strcpy(new_char, str);
    return new_char;
}


/* For Statement */

/**
 * @brief 文を生成
 *
 * @param type 文の種類
 * @return 生成された文
 */
static Statement* cs_create_statement(StatementType type) {
    //Expression* expr = (Expression*)cs_malloc(sizeof(Expression));   
    Statement* stmt = (Statement*)cs_malloc(sizeof(Statement));
    stmt->type = type;
    return stmt;    
}

/**
 * @brief 式文を文に変換
 *
 * @param expr 式
 * @return 式文に変換された文
 */
Statement* cs_create_expression_statement(Expression* expr) {
    Statement* stmt = cs_create_statement(EXPRESSION_STATEMENT);
    stmt->u.expression_s = expr;
    return stmt;
}


/**
 * @brief 基本型の判定
 *
 * @param type 基本型
 * @return 基本型ポインタ
 */
TypeSpecifier* cs_create_type_specifier(CS_BasicType type) {
    TypeSpecifier* ts = (TypeSpecifier*)cs_malloc(sizeof(TypeSpecifier));
    ts->basic_type = type;

    return ts;
}

/**
 * @brief 宣言文を作成
 *
 * @param type 宣言の型
 * @param name 宣言の名前
 * @param initializer 初期化子
 * @return 宣言オブジェクト
 */
static Declaration* cs_create_declaration(CS_BasicType type, char* name, Expression* initializer) {
    Declaration* decl = (Declaration*)cs_malloc(sizeof(Declaration));
    decl->type = cs_create_type_specifier(type);
    decl->name = name;
    decl->initializer = initializer;
    decl->index = -1;
    decl->scope_level = -1;
    return decl;        
}

/**
 * @brief 宣言文を作成
 *
 * @param type 宣言の型
 * @param name 宣言の名前
 * @param initializer 初期化子
 * @return 宣言文に変換された文
 */
Statement* cs_create_declaration_statement(CS_BasicType type, char* name, Expression* initializer) {
    Statement* stmt = cs_create_statement(DECLARATION_STATEMENT);
    stmt->u.declaration_s = cs_create_declaration(type, name, initializer);   
    return stmt;    
}


/**
 * @brief 文のリスト を作成する
 *
 * @param stmt 文のリスト に追加する文
 * @return 作成された 文のリスト
 */
StatementList* cs_create_statement_list(Statement* stmt) {
    StatementList* stmt_list = (StatementList*)cs_malloc(sizeof(StatementList));
    stmt_list->stmt = stmt;
    stmt_list->next = NULL;
    return stmt_list;
}

/**
 * @brief ブロック文を作成
 *
 * @param stmt_list ブロック文に含める文のリスト
 * @return 作成されたブロック文
 */
Statement* cs_create_block_statement(StatementList* stmt_list) {
    Statement* stmt = (Statement*)cs_malloc(sizeof(Statement));
    stmt->type = BLOCK_STATEMENT;
    stmt->u.block_s = stmt_list;
    return stmt;
}

/**
 * @brief IF文を作成
 *
 * @param expr 条件式
 * @param stmt_then then節
 * @param stmt_else else節
 * @return 作成されたIF文
 */
Statement* cs_create_if_statement(Expression* expr, Statement* stmt_then, Statement* stmt_else) {
    Statement* stmt = (Statement*)cs_malloc(sizeof(Statement));
    stmt->type = IF_STATEMENT;
    stmt->u.if_s = cs_malloc(sizeof(*(stmt->u.if_s)));
    stmt->u.if_s->condition = expr;
    stmt->u.if_s->then_s = stmt_then;
    stmt->u.if_s->else_s = stmt_else;
    return stmt;
}

/**
 * @brief WHILE文を作成
 *
 * @param expr 条件式
 * @param stmt_body ループ本体
 * @return 作成されたWHILE文
 */
Statement* cs_create_while_statement(Expression* expr, Statement* stmt_body) {
    Statement* stmt = (Statement*)cs_malloc(sizeof(Statement));
    stmt->type = WHILE_STATEMENT;
    stmt->u.while_s = cs_malloc(sizeof(*(stmt->u.while_s)));
    stmt->u.while_s->condition = expr;
    stmt->u.while_s->body = stmt_body;
    return stmt;
}

/**
 * @brief FOR文を作成
 *
 * @param init_stmt 初期化文
 * @param condition 条件式
 * @param increment 増分式
 * @param body_stmt ループ本体
 * @return 作成されたFOR文
 */
Statement* cs_create_for_statement(Statement* init_stmt, Expression* condition, Expression* increment, Statement* body_stmt) {
    Statement* stmt = (Statement*)cs_malloc(sizeof(Statement));
    stmt->type = FOR_STATEMENT;
    stmt->u.for_s = cs_malloc(sizeof(*(stmt->u.for_s)));
    stmt->u.for_s->init_s = init_stmt;
    stmt->u.for_s->condition = condition;
    stmt->u.for_s->increment = increment;
    stmt->u.for_s->body = body_stmt;
    return stmt;
}

/**
 * @brief 宣言文のリストを作成
 *
 * @param decl 宣言文
 * @return 作成されたリスト
 */
DeclarationList* cs_create_declaration_list(Declaration* decl) {
    DeclarationList* list = cs_malloc(sizeof(DeclarationList));
    list->next = NULL;
    list->decl = decl; 
    return list;
}


/**
 * @brief 関数宣言を生成
 *
 * @param type 関数の型
 * @param name 関数の名前
 * @return 生成された関数宣言
 */
FunctionDeclaration* cs_create_function_declaration(CS_BasicType type, char *name, Statement* body) {

    FunctionDeclaration* decl = (FunctionDeclaration*)cs_malloc(sizeof(FunctionDeclaration));
    decl->type = cs_create_type_specifier(type);
    decl->name = name;
    decl->index = -1;
    decl->body = body;
    return decl;
}

/**
 * @brief 関数宣言のリストを作成
 *
 * @param func 関数宣言
 * @return 作成されたリスト
 */
FunctionDeclarationList* cs_create_function_declaration_list(FunctionDeclaration* func) {
    FunctionDeclarationList* list = cs_malloc(sizeof(FunctionDeclarationList));
    list->next = NULL;
    list->func = func;
    return list;
}

