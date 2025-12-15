<<<<<<< Updated upstream
# プログラミング言語の作成

## メンバー一覧
- AL23075 宇野智己
- AL23030 新原功将
- AL23028 神山琉暉

## 開発環境
- VSCode
    - Dev Container
- WSL
- Docker

## クローン
適当なディレクトリに移動して以下を実行してください．
```bash
git clone https://github.com/TOMONEKOLAB/MyLang.git
cd MyLang
git remote add origin https://github.com/TOMONEKOLAB/MyLang.git
git branch -M main
git push -u origin main
```

## 実行環境
### 開発環境
以下を実行するか，VSCodeの拡張機能であるDevContainerを利用して実行してください．  
別にこの開発環境でもビルドと実行自体は可能なので，この環境で実行してもらってもいいです．  
コマンドはWindows11(WSL上ではないです)である前提です．  
```bash
docker build -f .devcontainer/Dockerfile -t mylang-dev --target dev .
docker run -it --rm -v "${pwd}:/workspace" --name mylang-dev mylang-dev
```

### ビルド
```bash
docker build -f .devcontainer/Dockerfile　-t mylang-build --target build .
```

### 実行
```bash
docker build -f .devcontainer/Dockerfile -t mylang-runtime --target runtime .
docker run --rm mylang-runtime
```

## 拡張する事項
### ブロック
***
#### テスト
`/comp`へ移動して以下を実行してください．
```bash
make blockt
./blockt
```
#### コードの生成
`/`へ移動して以下を実行してください．
```bash
./comp/cgent ./comp/tests/block.cs
cp a.csb ./svm
cd svm
./svm a.csb
```
***
- 制御構文
    - if - else文
    - while文
    - for文
- print文での表示

## Gitのブランチについて
基本的に1つの要素につき1つのブランチを切るようにしてください．
=======
# プログラミング言語の作成

## メンバー一覧
- AL23075 宇野智己
- AL23030 新原功将
- AL23000 John Doe

## 開発環境
- VSCode
    - Dev Container
- WSL
- Docker

## クローン
適当なディレクトリに移動して以下を実行してください．
```bash
git clone https://github.com/TOMONEKOLAB/MyLang.git
cd MyLang
git remote add origin https://github.com/TOMONEKOLAB/MyLang.git
git branch -M main
git push -u origin main
```

## 実行環境
### 開発環境
以下を実行するか，VSCodeの拡張機能であるDevContainerを利用して実行してください．  
別にこの開発環境でもビルドと実行自体は可能なので，この環境で実行してもらってもいいです．  
コマンドはWindows11(WSL上ではないです)である前提です．  
```bash
docker build -f .devcontainer/Dockerfile -t mylang-dev --target dev .
docker run -it --rm -v "${pwd}:/workspace" --name mylang-dev mylang-dev
```

### ビルド
```bash
docker build -f .devcontainer/Dockerfile　-t mylang-build --target build .
```

### 実行
```bash
docker build -f .devcontainer/Dockerfile -t mylang-runtime --target runtime .
docker run --rm mylang-runtime
```

## 拡張する事項
- ブロック
- 制御構文
    - if - else文
    - while文
    - for文
- print文での表示

## Gitのブランチについて
基本的に1つの要素につき1つのブランチを切るようにしてください．
>>>>>>> Stashed changes
