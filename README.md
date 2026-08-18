# Terminal Tetris

C++とcursesで動作する、ターミナル用のシンプルなテトリスです。
元の Tiny Tetris をもとに、スコアやレベルなどの機能を追加しています。
ソースコードには、処理内容を説明する日本語コメントを記載しています。

## 主な機能

- スコア、消去ライン数、レベルの表示
- レベルアップによる落下速度の変化
- 次のブロックの表示
- ソフトドロップとハードドロップ
- 一時停止
- キーボードと矢印キーによる操作

## 必要な環境

- C++11に対応したC++コンパイラ
- cursesまたはncursesライブラリ

macOSでは、必要に応じてCommand Line Toolsをインストールしてください。

```bash
xcode-select --install
```

## コンパイル

```bash
clang++ -std=c++11 -Wall -Wextra tetris.cpp -lncurses -o tetris
```

Linuxなどでg++を使用する場合：

```bash
g++ -std=c++11 -Wall -Wextra tetris.cpp -lncurses -o tetris
```

## 起動

```bash
./tetris
```

## 操作方法

| キー | 操作 |
|---|---|
| `a` / 左矢印 | 左へ移動 |
| `d` / 右矢印 | 右へ移動 |
| `w` / 上矢印 | 回転 |
| `s` / 下矢印 | ソフトドロップ |
| `Space` | ハードドロップ |
| `p` | 一時停止・再開 |
| `q` | ゲーム終了 |

## ライセンスと由来

このプログラムは Conor Taylor による Tiny Tetris をもとに変更したものです。
ライセンスについては [LICENSE](LICENSE) を参照してください。
