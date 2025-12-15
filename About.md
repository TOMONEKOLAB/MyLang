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
