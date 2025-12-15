# About this project

このリポジトリは，簡易的なコンパイラとスタックベース仮想機（SVM）からなるツールチェーンです．入力の C-like ソース（`.cs`）をパースして AST を作成し，意味解析（MeanVisitor）でスコープ／型チェックを行い，CodegenVisitor でバイトコード（`.csb`）を生成，最後に SVM で実行します．

以下に主要ファイルごとの実装（関数・構造体）とその役割，処理の流れをまとめます．

---

## 主要ファイルと実装内容

- `comp/csua.h`
  - 主要型定義（`Declaration`, `Expression`, `Statement`, `DeclarationList`, `CS_Compiler`, `CS_Executable` など）と API プロトタイプ．
  - `Declaration` に `name`, `type`, `initializer`, `index`, `scope_level` を持つ（`scope_level`: 0=グローバル，1+ = ブロック深度）．
  - `CS_Compiler` は `storage`, `stmt_list`, `decl_list`, `func_list`, `current_line` を保持．
  - `CS_Executable` に定数プール・グローバル変数・ローカル変数・コードデータを保持するフィールドを定義．

- `comp/create.c`
  - AST 作成ユーティリティ：`cs_create_*` 系関数群（`cs_create_declaration`, `cs_create_block_statement`, `cs_create_expression_statement` など）．
  - `cs_create_declaration()` は `Declaration` の初期化を行い `scope_level` を未決定（-1）で初期化．

- `comp/util.c`
  - コンパイラ共通ユーティリティ．
  - 宣言リストの連結：`cs_chain_declaration()`，文リストの連結 `cs_chain_statement_list()` 等．
  - ブロックスコープ管理：`cs_enter_block_scope()`, `cs_leave_block_scope()`（スタック構造でブロック毎の `DeclarationList` を保持）．
  - カレントスコープの宣言登録：`cs_add_decl_to_current_block(Declaration*)`（登録時に `scope_level` を設定し，ローカル用連番 `index` を付与，ローカル一覧を蓄積）．
  - ブロック内検索：`cs_search_decl_in_block(const char* name)`（内側→外側の順に検索）．
  - 現在スコープ深度取得：`cs_current_scope_level()`．
  - ローカル一覧取得：`cs_get_local_decl_list()`．

- `comp/traversor.c`
  - AST を再帰的に巡回する処理．`traverse_stmt()` / `traverse_expr()` とそれぞれの子ノードを再帰処理する `traverse_stmt_children()`, `traverse_expr_children()` を実装．
  - Visitor インターフェースの enter/leave を呼び出す仕組み．

- `comp/visitor.c`
  - ツリービュー用の `Visitor` 実装（デバッグ出力）．
  - 各式や文種別に対する enter/leave ハンドラをセットして返す `create_treeview_visitor()`．

- `comp/meanvisitor.c`
  - 意味解析用の Visitor（型検査，識別子解決，代入の型調整，ログ収集）．
  - 主要ハンドラ：`leave_identexpr`（識別子の解決，ブロック内検索→グローバル検索→関数検索），各演算子の型チェック（`leave_addexpr` 等），`enter_declstmt`（宣言登録の統一処理）
  - ブロック入退出時に `cs_enter_block_scope()` / `cs_leave_block_scope()` を呼び，`enter_declstmt` では `scope_level` に応じてグローバルは `compiler->decl_list` に，ローカルは `cs_add_decl_to_current_block()` に登録する．

- `comp/codegenvisitor.c`
  - バイトコード生成の Visitor 実装．
  - `gen_byte_code(CodegenVisitor*, SVM_Opcode, ...)`：バイト列へ opcode とオペランドを書き込む．
  - 定数は `CS_Executable.constant_pool` に追加，整数定数は `SVM_PUSH_INT` を出力．
  - 識別子参照時は `Declaration->scope_level` を見てグローバル（`SVM_PUSH_STATIC_*` / `SVM_POP_STATIC_*`）かローカル（`SVM_PUSH_STACK_*` / `SVM_POP_STACK_*`）命令を出力する．
  - 各式／文の leave ハンドラで適切な命令列を生成（加算で `SVM_ADD_INT` など）．

- `comp/codegentest.c`（コード生成ドライバ）
  - `copy_declaration()`：`compiler->decl_list`（グローバル）を `CS_Executable.global_variable` にコピー．
  - `copy_local_declaration()`：`cs_get_local_decl_list()` から集めたローカル宣言を `CS_Executable.local_variable` にコピー．
  - `code_generate()`：`create_codegen_visitor()` を使って AST を巡回しバイトコードを生成，`CS_Executable` を組み立てる．
  - `serialize()`：a.csb 形式でヘッダ，定数プール，グローバル/ローカルの型，コード，スタックサイズを書き出す．
  - `exec_disasm()`：生成した `CS_Executable` の逆アセンブル出力．

- `comp/Makefile`, `comp/scopetest.c`, `comp/tests/*.cs`
  - テスト／ビルドのターゲットや簡易テストドライバと `.cs` テストファイル．

---

## SVM 側（`svm/`）

- `svm/svm.h`
  - 命令コード列 `SVM_Opcode` を定義（`SVM_PUSH_INT`, `SVM_PUSH_STATIC_INT`, `SVM_PUSH_STACK_INT`, `SVM_POP_STATIC_INT`, `SVM_POP_STACK_INT`, `SVM_ADD_INT`, `SVM_INVOKE`, など）．
  - `SVM_Value`（`int ival` / `double dval` の union），`SVM_Constant`，`SVM_Function` を定義．
  - `SVM_VirtualMachine` 構造体に `constant_pool`, `global_variables`, `global_variable_types`, 新たに `local_variables`, `local_variable_types`, `local_variable_count`, `code`, `stack` 等を持つ．

- `svm/svm.c`
  - a.csb を読み込む `parse()`：ヘッダ → 定数プール → グローバル変数数と型 → ローカル変数数と型（拡張）→ コード → スタックサイズ を読み込む．
  - `init_svm()` にてグローバル・ローカル変数領域を初期化．
  - 命令実行ループ `svm_run()`：`fetch()` で opcode を読み `switch` により命令を処理．`SVM_PUSH_STATIC_INT`/`SVM_POP_STATIC_INT` はグローバルアクセス，`SVM_PUSH_STACK_INT`/`SVM_POP_STACK_INT` はローカルアクセス用に実装．
  - 逆アセンブルルーチン `disasm()` を提供．

- `svm/opinfo.c`
  - 各 opcode の名称，パラメータ仕様文字列（例 `'i'` = 2バイトオペランド），スタック影響量などを持つ `OpcodeInfo` テーブル `svm_opcode_info[]` を定義．

---

## 主な構造体（抜粋）

- `Declaration` (`comp/csua.h`)
  - `char *name` : 変数名
  - `TypeSpecifier *type` : 型情報
  - `Expression *initializer` : 初期化式（あれば）
  - `int index` : 実行時インデックス（グローバル配列かローカル配列のインデックス）
  - `int scope_level` : 0=グローバル，1+ = ブロック深度

- `Expression` (`comp/csua.h`)
  - `ExpressionKind kind` と `union` によりリテラル，識別子，二項演算子，代入などを表現
  - `TypeSpecifier *type` : 型推論／検査後にセットされる
  - `int line_number` : 解析時の行番号

- `Statement` / `StatementList`
  - ブロック／宣言／式文を表す．ブロックは `StatementList*` を持つ．

- `CS_Compiler` (`comp/csua.h`)
  - `MEM_Storage storage`，`StatementList* stmt_list`，`DeclarationList* decl_list`（グローバル）等を保持

- `CS_Executable` (`comp/csua.h`)
  - `constant_pool`, `global_variable[]/count`, `local_variable[]/count`, `code`, `code_size` を持ち，`codegentest` がこれを `a.csb` としてシリアライズする

- `SVM_VirtualMachine` (`svm/svm.h`)
  - `constant_pool_count`/`constant_pool`
  - `global_variable_count`/`global_variables`/`global_variable_types`
  - `local_variable_count`/`local_variables`/`local_variable_types`
  - `code`/`code_size`, `stack`/`stack_size`, 実行ポインタ `pc`, スタックポインタ `sp` など

---

## 全体の処理フロー（高レベル）

1. パース段階
   - `CS_compile()` が `yyparse()` を呼び，`csua.y`（Bison）により AST を生成．
   - パーサは `translation_unit` ごとに関数定義は `compiler->func_list`，文は `compiler->stmt_list` にチェインする．

2. 意味解析（MeanVisitor）
   - `do_mean_check()` が `MeanVisitor` を生成し，`traverse_stmt` で AST を巡回する．
   - ブロック開始で `cs_enter_block_scope()`，終了で `cs_leave_block_scope()` を呼ぶ．
   - `enter_declstmt()` で宣言を登録：グローバルは `compiler->decl_list`，ローカルは `cs_add_decl_to_current_block()` に登録して `scope_level` とローカル用 `index` を割り当てる．
   - 識別子参照は `cs_search_decl_in_block()` → `cs_search_decl_global()` → `cs_search_function()` の順で解決され，`Expression->type` がセットされる．

3. コード生成（CodegenVisitor）
   - `code_generate()` が `CodegenVisitor` を作成し，AST を巡回して `CS_Executable` の `constant_pool` と `code` を構築する．
   - 参照先の `Declaration->scope_level` により命令を切り替え（グローバル：`PUSH/POP_STATIC`，ローカル：`PUSH/POP_STACK`）．
   - 生成後，`CS_Executable` は `exec->global_variable`（グローバル定義）と `exec->local_variable`（収集されたローカル）を持つ．

4. シリアライズ
   - `serialize()` が `CS_Executable` を a.csb 形式で書き出す．フォーマットはヘッダ→定数プール→グローバル数+型→ローカル数+型→コード長+コード→スタックサイズ．

5. 実行（SVM）
   - SVM は a.csb を読み込んで `SVM_VirtualMachine` を初期化し，`init_svm()` でグローバル/ローカル領域をゼロ初期化する．
   - 命令実行ループで各 opcode を実行し，ローカルとグローバルはそれぞれの領域に対して読み書きされる．

---

## 将来的な改善候補
- ローカル変数をブロックフレーム単位で割り当てる（現在は全ローカルを連番で確保するため，スコープ解放や再利用が改善可能）．
- `double` 型やその他の型のローカル対応のテストとバラエティ増強．
- パーサ段階でのスコープ情報付与（パース直後にグローバル/ローカルを分離することで意味解析を簡潔にする）．

---

このドキュメントは主要な実装箇所とその責務，処理フローを，現行の実装に沿ってまとめたものです．ファイル内の関数／型の完全なシンボル一覧を自動抽出して追記することもできます．希望があれば自動抽出して反映します．
# プロジェクト概要

このリポジトリは小さなコンパイラ/仮想マシン（SVM）ツールチェーンを含み，C-like のソース（.cs）からバイトコード（.csb）を生成して SVM で実行/逆アセンブルできる構成になっています．以下に主要ファイルと，そこに実装されている主な関数/構造体と役割をまとめます．

---

## comp/（コンパイラ側）

### comp/codegentest.c
- 役割: コンパイル後のコード生成ドライバ．コンパイラ出力を CS_Executable に変換し，逆アセンブル表示とバイナリ（a.csb）出力を行う．
- 主な関数:
  - `copy_declaration(CS_Compiler*, CS_Executable*)`  
    コンパイラのグローバル宣言リストを CS_Executable の `global_variable` 配列へコピー．
  - `copy_local_declaration(CS_Executable*)`  
    ローカル宣言（`cs_get_local_decl_list()` から取得）を `local_variable` 配列へコピー．
  - `code_generate(CS_Compiler*)`  
    CodegenVisitor を用いて命令列を生成し，CS_Executable を組み立てる．
  - `serialize(CS_Executable*)`  
    実行ファイルフォーマット（a.csb）で定義済みヘッダ，定数プール，グローバル/ローカル型，コード，スタックサイズなどを書き出す．
  - `exec_disasm(CS_Executable*)`  
    生成コードの逆アセンブルと定数/変数一覧を表示するユーティリティ．
- 使う構造体:
  - `CS_Executable`（フィールド: code, code_size, constant_pool, global_variable, global_variable_count, local_variable, local_variable_count など）

### comp/codegenvisitor.c
- 役割: AST を巡回して SVM 命令列を生成する CodegenVisitor 実装．
- 主な関数/ハンドラ:
  - `create_codegen_visitor(CS_Compiler*, CS_Executable*)`  
    Visitor 構造を初期化して表現種別ごとの enter/leave ハンドラをセット．
  - `gen_byte_code(CodegenVisitor*, SVM_Opcode, ...)`  
    バイト列へ opcode とオペランドを書き込む．可変長オペランド（'i'）をサポート．
  - 各種 enter/leave ハンドラ（`enter_intexpr` / `leave_intexpr` / `leave_identexpr` / `leave_addexpr` / `leave_exprstmt` / `enter_declstmt` / `leave_declstmt` / `enter_blockstmt` / `leave_blockstmt` など）  
    - `leave_intexpr`：定数を定数プールに追加し `SVM_PUSH_INT` を生成．
    - `leave_identexpr`：識別子（関数/変数）への参照で，`scope_level` に応じて静的（`SVM_PUSH_STATIC_*` / `SVM_POP_STATIC_*`）かローカル（`SVM_PUSH_STACK_*` / `SVM_POP_STACK_*`）命令を生成．
    - 代入時は `VISIT_NOMAL_ASSIGN` 状態で POP 命令を生成し，必要ならネスト代入で再 PUSH．
- 使うデータ:
  - `CodegenVisitor`（内部に `exec`, `code`, `pos`, `current_code_size`, `CODE_ALLOC_SIZE`, `v_state`, `assign_depth` などを保持）
  - `svm_opcode_info[]`（opcode のメタ情報：opname，parameter，スタック変化量等）

### comp/create.c
- 役割: AST ノード（宣言やブロックなど）の生成ユーティリティ．
- 主な関数（存在が言及されている）:
  - `cs_create_declaration(...)`：Declaration を生成（`scope_level` を -1 初期化する変更あり）．
  - `cs_create_block_statement(...)`：ブロック文の AST を生成．

### comp/traversor.c / comp/visitor.c
- 役割: AST を深さ優先で巡回する基盤（traverse_stmt など）．Visitor インターフェース（enter/leave/notify リスト）を提供．

### comp/meanvisitor.c
- 役割: 意味解析（意味解析段階の visitor）．宣言のスコープ登録や識別子解決に関与．
- 変更点（実装経緯）:
  - 以前は declstmt が init_storage フェーズと通常 traversal の両方で処理されていたが，`enter_declstmt` に統一して `scope_level` を設定するように修正済み．
  - ブロックの enter/leave でスコープスタック操作（`cs_enter_block_scope()` / `cs_leave_block_scope()`）を呼ぶ．

### comp/util.c / comp/csua.h
- 役割: コンパイラのユーティリティ/共有型定義．
- 主な関数（実装/プロトタイプ）:
  - `cs_enter_block_scope()` / `cs_leave_block_scope()`：ブロックスコープの push/pop．
  - `cs_add_decl_to_current_block(Declaration*)`：現在スコープへ宣言を登録し，ローカルインデックス/`scope_level` を設定．
  - `cs_search_decl_in_block(const char* name)`：内側→外側の順にブロックスコープから宣言を検索（シャドー処理をサポート）．
  - `cs_current_scope_level()`：現在のスコープ深さを返す（0 = グローバル，1 以上 = ブロック）．
  - `cs_get_local_decl_list()`：現在収集されたローカル宣言リストを返す（codegentest が利用）．
- 主な型:
  - `Declaration`：変数/関数宣言．フィールドに `name`, `type`, `index`, `scope_level` など．
  - `DeclarationList`：宣言の連結リスト．

### comp/Makefile, comp/scopetest.c, comp/tests/scope.cs
- `Makefile`：`scpt` ターゲットなどテストビルドターゲットを追加済み．
- `comp/scopetest.c`：テスト用ドライバ（Codegen のテスト起点）．
- `comp/tests/scope.cs`：スコープ動作を検証するソーステスト．

---

## svm/（仮想マシン側）

### svm/svm.h / svm/svm.c
- 役割: 実行時 VM（SVM）の定義と実装．バイトコード実行，命令セット情報，逆アセンブル情報を保持．
- 主なデータ/関数:
  - `svm_opcode_info[]`：各 opcode の名称，パラメータ仕様，スタック影響量を定義するテーブル．
  - SVM 命令（例）: `SVM_PUSH_INT`, `SVM_PUSH_STATIC_INT`, `SVM_PUSH_STACK_INT`, `SVM_POP_STATIC_INT`, `SVM_POP_STACK_INT`, `SVM_INVOKE`, `SVM_ADD_INT` など．
  - 実行時の変数領域: `global_variables`（既存）に加え，`local_variables`（ローカル用領域）を追加している．
  - バイナリ読み込みと実行ルーチン（a.csb を読み込んで実行する機能）．

---

## その他共通/ユーティリティ

### memory/MEM.h, memory 実装
- 役割: メモリ管理ラッパ．`MEM_malloc`, `MEM_free`, `MEM_strdup`, `MEM_realloc`, `MEM_dump_memory` などを提供．プロジェクト全体で使用．

### AST/コンパイラ型（概要）
- `CS_Compiler`：コンパイラ本体のコンテキスト．`decl_list`, `stmt_list` 等を保持．
- `StatementList`, `Statement`：文リスト/文ノード．
- `Expression`：式ノード．種類に応じた union を持つ．
- `TypeSpecifier`：型情報（basic_type など）．

---

## 想定ワークフロー（現在）
1. ソース（.cs）を `CS_create_compiler()` → `CS_compile()` でパース/意味解析．
2. `codegentest`（または他のドライバ）が `code_generate()` を呼び，CodegenVisitor が AST を巡回して `CS_Executable` を構築．
3. `codegentest` が逆アセンブル表示（exec_disasm）とバイナリ（a.csb）出力（serialize）を行う．
4. SVM が a.csb を読み実行する．ローカル/グローバル区別に基づき適切な命令が生成・実行される．

---

## 注意点・今後の改善候補（要点）
- Declaration の `scope_level` を基に静的/ローカル命令を切り替える実装がある（codegenvisitor の `leave_identexpr` 等）．
- ローカル変数は `cs_get_local_decl_list()` で収集され，実行ファイルに列挙される．より厳密なフレーム/オフセット管理にリファクタ可能．
- 宣言登録は `meanvisitor` の `enter_declstmt` に統一されている（初期化フェーズと traversal の重複を解消済み）．

---
