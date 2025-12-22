/* 
 * File:   csua.h
 * Author: hiroaki
 *
 * Created on October 1, 2018, 1:06 PM
 */

#ifndef _CSUA_H_
#define _CSUA_H_
#include <stdio.h>
#include <stdint.h>
#include "../memory/MEM.h"

typedef struct Expression_tag Expression;           // 式
typedef struct ExpressionList_tag ExpressionList;   // 式のリスト
typedef struct Visitor_tag Visitor;                 // AST作成のためのVisitor
typedef struct MeanVisitor_tag MeanVisitor;         // 意味解析器
typedef struct CodegenVisitor_tag CodegenVisitor;   // コード生成器
typedef struct CS_Compiler_tag CS_Compiler;         // コンパイラ

typedef struct TypeSpecifier_tag TypeSpecifier;     // 型指定子
typedef struct Statement_tag Statement;             // 文

typedef enum {
    CS_FALSE = 0,                                   // false
    CS_TRUE = 1                                     // true
} CS_Boolean;                                       // boolean型


typedef enum {
    CS_BOOLEAN_TYPE,                                // boolean
    CS_INT_TYPE,                                    // int
    CS_DOUBLE_TYPE,                                 // double
    CS_BASIC_TYPE_PLUS_ONE,                         // 終端/カウント用の値
} CS_BasicType;                                     // 基本型

typedef enum {
    CS_INT_TO_DOUBLE = 1,                           // int -> double
    CS_DOUBLE_TO_INT,                               // double -> int
} CS_CastType;                                      // キャストの種類

struct TypeSpecifier_tag {                           // 型指定子
    CS_BasicType basic_type;                         // 基本型
};

typedef struct {
    char          *name;                             // 変数名
    TypeSpecifier *type;                             // 型
    Expression    *initializer;                      // 初期化式
    int           index;                             // 変数番号
    int           scope_level;                       // ブロックの深さ
} Declaration;                                       // 宣言

typedef struct {
    char          *name;                             // 関数名
    TypeSpecifier *type;                             // 型
    int            index;                            // 関数番号
} FunctionDeclaration;                               // 関数宣言

typedef enum {
    BOOLEAN_EXPRESSION = 1,                         // booleanリテラル
    DOUBLE_EXPRESSION,                              // doubleリテラル
    INT_EXPRESSION,                                 // intリテラル
    IDENTIFIER_EXPRESSION,                          // 識別子
    INCREMENT_EXPRESSION,                           // ++expr か expr++         
    DECREMENT_EXPRESSION,                           // --expr か expr--
    FUNCTION_CALL_EXPRESSION,                       // 関数呼び出し
    MINUS_EXPRESSION,                               // -expr
    LOGICAL_NOT_EXPRESSION,                         // !expr
    MUL_EXPRESSION,                                 // *
    DIV_EXPRESSION,                                 // /
    MOD_EXPRESSION,                                 // %
    ADD_EXPRESSION,                                 // +
    SUB_EXPRESSION,                                 // -
    GT_EXPRESSION,                                  // >
    GE_EXPRESSION,                                  // >=
    LT_EXPRESSION,                                  // <
    LE_EXPRESSION,                                  // <=
    EQ_EXPRESSION,                                  // ==
    NE_EXPRESSION,                                  // !=
    LOGICAL_AND_EXPRESSION,                         // &&
    LOGICAL_OR_EXPRESSION,                          // ||
    ASSIGN_EXPRESSION,                              // =
    CAST_EXPRESSION,                                // キャスト
    EXPRESSION_KIND_PLUS_ONE                        // 終端/カウント用の値
} ExpressionKind;                                   // 式の種類



typedef struct {
    Expression  *function;                          // 関数
    ExpressionList *argument;                       // 引数
} FunctionCallExpression;                           // 関数呼び出し式

typedef struct {
    char *name;                                     // 識別子名
    CS_Boolean is_function;                         // 関数か変数か
    union {
        Declaration         *declaration;           // 変数宣言
        FunctionDeclaration *function;              // 関数宣言
    }u;                                             // 関数宣言か変数宣言か
} IdentifierExpression;                             // 識別子式

typedef struct {
    Expression *left;                               // 左辺
    Expression *right;                              // 右辺
} BinaryExpression;                                 // 二項演算子式

typedef enum {
    ASSIGN = 1,                                     // =
    ADD_ASSIGN,                                     // +=
    SUB_ASSIGN,                                     // -=
    MUL_ASSIGN,                                     // *=
    DIV_ASSIGN,                                     // /=
    MOD_ASSIGN,                                     // %=
    ASSIGN_PLUS_ONE                                 // 終端/カウント用の値
} AssignmentOperator;                               // 代入演算子の種類

typedef struct {
    CS_CastType ctype;                              // キャストの種類
    Expression* expr;                               // キャスト対象の式
} CastExpression;                                   // キャスト式 

typedef struct {
    AssignmentOperator aope;                        // 代入演算子の種類
    Expression         *left;                       // 左辺
    Expression         *right;                      // 右辺
} AssignmentExpression;                             // 代入式

struct Expression_tag {                                     // 式
    ExpressionKind kind;                                    // どんな式か
    TypeSpecifier* type;                                    // 式の型（返り値）
    int line_number;                                        // それが書かれている行番号
    union {
        double                 double_value;                // 保持している値（double）
        int                    int_value;                   // 保持している値（int）
        CS_Boolean             boolean_value;               // 保持している値（boolean）
        IdentifierExpression   identifier;                  // 変数名
        Expression             *inc_dec;                    // ++ or --
        FunctionCallExpression function_call_expression;    // 関数呼び出し
        Expression             *minus_expression;           // -expr
        Expression             *logical_not_expression;     // !expr
        BinaryExpression       binary_expression;           // 二項演算子
        AssignmentExpression   assignment_expression;       // 代入式
        CastExpression         cast_expression;             // キャスト式
    } u;
};


/*  Statement */

typedef enum {
    EXPRESSION_STATEMENT = 1,                               // 式文
    DECLARATION_STATEMENT,                                  // 宣言文
    BLOCK_STATEMENT,                                        // ブロック文
    IF_STATEMENT,                                           // if文
    STATEMENT_TYPE_COUNT_PLUS_ONE                           // 終端/カウント用の値
} StatementType;                                            // 文の種類


struct Statement_tag {                                      // 文
    StatementType type;                                     // 文の種類
    int           line_number;                              // 行番号
    union {
        Expression   *expression_s;                         // 式文
        Declaration  *declaration_s;                        // 宣言文
        struct StatementList_tag *block_s;                  // ブロック文
        struct {
            Expression *condition;                          // 条件式
            Statement  *then_s;                             // then節
            Statement  *else_s;                             // else節
        } *if_s;                                            // if文
    }u;
};

/* Temporary used */
typedef struct ExpressionList_tag {
    Expression *expression;
    struct ExpressionList_tag *next;
} ExpressionList;                                           // 式リスト

typedef struct StatementList_tag {
    Statement *stmt;
    struct StatementList_tag *next;
} StatementList;                                            // 文リスト

typedef struct DeclarationList_tag {
    Declaration* decl;
    struct DeclarationList_tag *next;
} DeclarationList;                                           // 宣言リスト

typedef struct FunctionDeclarationList_tag {
    FunctionDeclaration                *func;
    struct FunctionDeclarationList_tag *next;
} FunctionDeclarationList;                                   // 関数宣言リスト

struct CS_Compiler_tag {                                     // コンパイラ
    MEM_Storage      storage;                                // メモリ管理用ストレージ
    ExpressionList          *expr_list;                      // 式リスト
    StatementList           *stmt_list;                      // 文リスト
    DeclarationList         *decl_list;                      // 宣言リスト
    FunctionDeclarationList *func_list;                      // 関数宣言リスト
    int current_line;                                        // 現在の行番号
};

/* For Code Generation */

typedef struct {
    char          *name;                                    // 変数名
    TypeSpecifier *type;                                    // 変数の型
} CS_Variable;                                              // 変数

typedef enum {
    CS_CONSTANT_INT,                                        // int定数
    CS_CONSTANT_DOUBLE                                      // dbouble定数
} CS_ConstantType;                                          // 定数の種類

typedef struct {
    CS_ConstantType type;                                   // 定数の種類
    union {
      int    c_int;                                         // int定数の値
      double c_double;                                      // double定数の値
    }u;
} CS_ConstantPool;                                          // 定数の値


typedef struct {
    uint32_t         constant_pool_count;                   // 定数プールの数
    CS_ConstantPool *constant_pool;                         // 定数プール
    uint32_t         global_variable_count;                 // グローバル変数の数
    CS_Variable     *global_variable;                       // グローバル変数
    uint32_t        code_size;                              // バイトコードサイズ
    uint8_t         *code;                                  // バイトコード
    uint32_t         local_variable_count;                  // ローカル変数の数
    CS_Variable     *local_variable;                        // ローカル変数
    uint32_t        *local_variable_scope_level;            // 各ローカル変数のスコープ深さ
} CS_Executable;                                            // コンパイル済みプログラム





/* create.c */
//Expression* cs_create_expression(ExpressionKind ekind);
void* cs_malloc(size_t size);
Expression* cs_create_int_expression(int v);
Expression* cs_create_double_expression(double v);
Expression* cs_create_boolean_expression(CS_Boolean v);
Expression* cs_create_identifier_expression(char* identifier);
Expression* cs_create_inc_dec_expression(Expression* id_expr, ExpressionKind inc_dec);
Expression* cs_create_function_call_expression(Expression* function, ExpressionList* args); //print変更
Expression* cs_create_minus_expression(Expression* operand);
Expression* cs_create_logical_not_expression(Expression* operand);
Expression* cs_create_binary_expression(ExpressionKind kind, Expression* left, Expression* right);
Expression* cs_create_assignment_expression(Expression* left, AssignmentOperator aope, Expression* operand);
Expression* cs_create_cast_expression(CS_CastType ctype, Expression* operand);
void delete_storage();
ExpressionList* cs_chain_expression_list(ExpressionList* list, Expression* expr);
char* cs_create_identifier(const char* str);

Statement* cs_create_expression_statement(Expression* expr);
Statement* cs_create_declaration_statement(CS_BasicType type, char* name, Expression* initializer);
Statement* cs_create_block_statement(StatementList* stmt_list);
Statement* cs_create_if_statement(Expression* expr, Statement* stmt_then, Statement* stmt_else);
StatementList* cs_create_statement_list(Statement* stmt);


DeclarationList* cs_create_declaration_list(Declaration* decl);
TypeSpecifier* cs_create_type_specifier(CS_BasicType type);

FunctionDeclaration* cs_create_function_declaration(CS_BasicType type, char *name);
FunctionDeclarationList* cs_create_function_declaration_list(FunctionDeclaration* func);


/* interface.c */
CS_Compiler* CS_create_compiler();
CS_Boolean CS_compile(CS_Compiler* compiler, FILE *fin);
void CS_delete_compiler(CS_Compiler* compiler);

/* util.c */
void cs_set_current_compiler(CS_Compiler *compiler);
CS_Compiler* cs_get_current_compiler();
DeclarationList* cs_chain_declaration(DeclarationList* decl_list, Declaration* decl);
StatementList* cs_chain_statement_list(StatementList* stmt_list, Statement* stmt);
FunctionDeclarationList* cs_chain_function_declaration_list(FunctionDeclarationList* func_list, FunctionDeclaration* func);
Declaration* cs_search_decl_in_block(const char* name);
DeclarationList* cs_get_local_decl_list();
Declaration* cs_search_decl_global(const char* name);
FunctionDeclaration* cs_search_function(const char* name);
/* Block scope management */
void cs_enter_block_scope();
void cs_leave_block_scope();
void cs_add_decl_to_current_block(Declaration* decl);
int cs_current_scope_level();


/* scanner.c */
int get_current_line();
#endif /* CSUA_H */

