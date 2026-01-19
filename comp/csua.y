%{
#include <stdio.h>
#define YYDEBUG 1
#include "csua.h"    

int yyerror(char const *str);
int yylex();
%}
%union{
    int                  iv;
    double               dv;
    char                *name;
    Expression          *expression;
    ExpressionList      *expression_list; //print追加
    Statement           *statement;
    StatementList       *statement_list;
    FunctionDeclaration *function_declaration;
    AssignmentOperator   assignment_operator;
    CS_BasicType         type_specifier;
}

%token LP
%token RP
%token LC
%token RC
%token COMMA
%token LOGICAL_AND
%token LOGICAL_OR
%token EQ
%token ASSIGN_T
%token NE
%token GT
%token GE
%token LE
%token LT
%token SEMICOLON
%token COLON
%token ADD
%token SUB
%token MUL
%token DIV
%token MOD
%token ADD_ASSIGN_T
%token SUB_ASSIGN_T
%token MUL_ASSIGN_T
%token DIV_ASSIGN_T
%token MOD_ASSIGN_T
%token INCREMENT
%token DECREMENT
%token EXCLAMATION
%token DOT

%token <iv>   INT_LITERAL
%token <dv>   DOUBLE_LITERAL
%token <name> IDENTIFIER


%token IF
%token ELSE
%token ELSIF
%token WHILE
%token FOR
%token RETURN
%token BREAK
%token CONTINUE
%token TRUE_T
%token FALSE_T
%token BOOLEAN_T
%token INT_T
%token DOUBLE_T
%token STRING_T

%type <expression> expression assignment_expression logical_or_expression
                 logical_and_expression equality_expression relational_expression
                 additive_expression multiplicative_expression unary_expression
                 postfix_expression primary_expression
                 
%type <assignment_operator> assignment_operator
%type <type_specifier> type_specifier
%type <statement> statement declaration_statement control_statement else_statement
%type <statement_list> statement_list
%type <function_declaration> function_definition

//print追加
%type <expression_list> argument_expression_list opt_argument_expression_list


%%
translation_unit
        : definition_or_statement  
        | translation_unit definition_or_statement 
	;
definition_or_statement
        : function_definition
        {
           CS_Compiler* compiler = cs_get_current_compiler();
           if (compiler) {
               compiler->func_list = cs_chain_function_declaration_list(compiler->func_list, $1);
           }
        }
        | statement  
        {
           printf("DEBUG: Before chaining statement\n");
           CS_Compiler* compiler = cs_get_current_compiler();
           if (compiler) {
               compiler->stmt_list = cs_chain_statement_list(compiler->stmt_list, $1);
           }
           printf("DEBUG: After chaining statement\n");
        }
        ;

function_definition
        : type_specifier IDENTIFIER LP RP SEMICOLON { $$ = cs_create_function_declaration($1, $2, NULL);}
        | type_specifier IDENTIFIER LP RP LC statement_list RC
        {
        /* statement_list をブロック化して body とする */
        Statement* body = cs_create_block_statement($6);
        /* 本体(body)を持つ関数定義を作成 */
        $$ = cs_create_function_declaration($1, $2, body);
        }
        ;

statement
	: expression SEMICOLON 
                {
                        $$ = cs_create_expression_statement($1);
                }
                | declaration_statement { $$ = $1; }
                | LC RC { $$ = cs_create_block_statement(NULL); }
                | LC statement_list RC { $$ = cs_create_block_statement($2); }
                | control_statement
                ;

control_statement
                : IF LP expression RP statement else_statement
                {
                        $$ = cs_create_if_statement($3, $5, $6);
                }
                | WHILE LP expression RP statement
                {
                        $$ = cs_create_while_statement($3, $5);
                }
                | FOR LP declaration_statement expression SEMICOLON expression RP statement
                {
                        $$ = cs_create_for_statement($3, $4, $6, $8);
                }
                | FOR LP expression SEMICOLON expression SEMICOLON expression RP statement
                {
                        Statement *init_s = cs_create_expression_statement($3);
                        $$ = cs_create_for_statement(init_s, $5, $7, $9);              
                }

                ;

else_statement
                : 
                { $$ = NULL; }
                | ELSE statement
                {
                        $$ = $2;
                }
                | ELSIF LP expression RP statement else_statement
                {
                        $$ = cs_create_if_statement($3, $5, $6);
                }

statement_list
                : statement { $$ = cs_create_statement_list($1); }
                | statement_list statement { $$ = cs_chain_statement_list($1, $2); }
                ;
        
declaration_statement
        : type_specifier IDENTIFIER SEMICOLON 
        { 
            $$ = cs_create_declaration_statement($1, $2, NULL); 
        }
        | type_specifier IDENTIFIER ASSIGN_T expression SEMICOLON 
        {
            $$ = cs_create_declaration_statement($1, $2, $4); 
        }
        ;
        
        
type_specifier
        : BOOLEAN_T { $$ = CS_BOOLEAN_TYPE; }
        | INT_T     { $$ = CS_INT_TYPE;     }
        | DOUBLE_T  { $$ = CS_DOUBLE_TYPE;  }
        ;

expression
	: assignment_expression 
         { 
             Expression* expr = $1;
//             printf("type = %d\n", expr->kind);
             $$ = $1;
         }
	;


assignment_expression
        : logical_or_expression
        | unary_expression assignment_operator assignment_expression 
        {
          $$ = cs_create_assignment_expression($1, $2, $3);
        }
        ;

assignment_operator
        : ASSIGN_T        { $$ = ASSIGN;     }
        | ADD_ASSIGN_T    { $$ = ADD_ASSIGN; }
        | SUB_ASSIGN_T    { $$ = SUB_ASSIGN; }
        | MUL_ASSIGN_T    { $$ = MUL_ASSIGN; }
        | DIV_ASSIGN_T    { $$ = DIV_ASSIGN; }
        | MOD_ASSIGN_T    { $$ = MOD_ASSIGN; }
        ;

logical_or_expression
        : logical_and_expression
        | logical_or_expression LOGICAL_OR logical_and_expression { $$ = cs_create_binary_expression(LOGICAL_OR_EXPRESSION, $1, $3);  }
        ;
logical_and_expression
        : equality_expression
        | logical_and_expression LOGICAL_AND equality_expression  { $$ = cs_create_binary_expression(LOGICAL_AND_EXPRESSION, $1, $3);  }
        ;

equality_expression
        : relational_expression
        | equality_expression EQ relational_expression { $$ = cs_create_binary_expression(EQ_EXPRESSION, $1, $3);  }
        | equality_expression NE relational_expression { $$ = cs_create_binary_expression(NE_EXPRESSION, $1, $3);  }
        ;

relational_expression
        : additive_expression
        | relational_expression GT additive_expression { $$ = cs_create_binary_expression(GT_EXPRESSION, $1, $3); }
        | relational_expression GE additive_expression { $$ = cs_create_binary_expression(GE_EXPRESSION, $1, $3); }
        | relational_expression LT additive_expression { $$ = cs_create_binary_expression(LT_EXPRESSION, $1, $3); }
        | relational_expression LE additive_expression { $$ = cs_create_binary_expression(LE_EXPRESSION, $1, $3); }
        ;

additive_expression
        : multiplicative_expression
        | additive_expression ADD multiplicative_expression  { $$ = cs_create_binary_expression(ADD_EXPRESSION, $1, $3); }
        | additive_expression SUB multiplicative_expression  { $$ = cs_create_binary_expression(SUB_EXPRESSION, $1, $3); }
        ;

multiplicative_expression
        : unary_expression
        | multiplicative_expression MUL unary_expression { $$ = cs_create_binary_expression(MUL_EXPRESSION, $1, $3); }
        | multiplicative_expression DIV unary_expression { $$ = cs_create_binary_expression(DIV_EXPRESSION, $1, $3); }
        | multiplicative_expression MOD unary_expression { $$ = cs_create_binary_expression(MOD_EXPRESSION, $1, $3); }
        ;

unary_expression
        : postfix_expression   
        | SUB unary_expression          { $$ = cs_create_minus_expression($2); }
        | EXCLAMATION unary_expression  { $$ = cs_create_logical_not_expression($2); }
        ;

postfix_expression
        : primary_expression
        | postfix_expression LP opt_argument_expression_list RP{ $$ = cs_create_function_call_expression($1, $3);} //print変更
        | postfix_expression INCREMENT { $$ = cs_create_inc_dec_expression($1, INCREMENT_EXPRESSION);}
        | postfix_expression DECREMENT { $$ = cs_create_inc_dec_expression($1, DECREMENT_EXPRESSION);}
        ;

//print追加
opt_argument_expression_list
        : { $$ = NULL; }
        | argument_expression_list { $$ = $1; }
        ;

//print追加
argument_expression_list
        : expression { $$ = cs_chain_expression_list(NULL,$1); }
        | argument_expression_list COMMA expression { $$ = cs_chain_expression_list($1, $3); }
        ;

/*
print();
print(1);
print(a,b+1,3);
これらが文法上通るように変更
*/


primary_expression
	: LP expression RP { $$ = $2;}
	| IDENTIFIER       { $$ = cs_create_identifier_expression($1); }
	| INT_LITERAL      { $$ = cs_create_int_expression($1); }
	| DOUBLE_LITERAL   { $$ = cs_create_double_expression($1); }
	| TRUE_T           { $$ = cs_create_boolean_expression(CS_TRUE); }
	| FALSE_T          { $$ = cs_create_boolean_expression(CS_FALSE); }
	;
%%
int
yyerror(char const *str)
{
    extern char *yytext;
    CS_Compiler* compiler = cs_get_current_compiler();
    if (compiler) {
        fprintf(stderr, "line %d :", compiler->current_line);
    }
    
    fprintf(stderr, "parser error near %s\n", yytext);
    return 0;
}
