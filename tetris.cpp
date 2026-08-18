#include <algorithm>
#include <curses.h>
#include <ctime>
#include <cstdlib>
#include <cstring>

// ================================================================
// ターミナルで遊べるテトリス
//
// Conor TaylorによるTiny Tetrisをもとに機能追加・日本語コメントなどの
// 変更を行った版です。ライセンスについては同梱のLICENSEを参照してください。
//
// ブロックの形は、元の Tiny Tetris で使われていた小さな数値データを
// そのまま利用しています。各数値には、ブロックの幅・高さと、4個の
// 正方形の座標が2ビットずつ詰め込まれています。
// ================================================================
const int BOARD_HEIGHT = 20;
const int BOARD_WIDTH = 10;

int shapeData[7][4] = {
    {431424, 598356, 431424, 598356},
    {427089, 615696, 427089, 615696},
    {348480, 348480, 348480, 348480},
    {599636, 431376, 598336, 432192},
    {411985, 610832, 415808, 595540},
    {247872, 799248, 247872, 799248},
    {614928, 399424, 615744, 428369},
};

// board は固定済みブロックだけを保存する20行×10列のゲーム盤です。
// 0は空きマス、1～7はブロックの種類（色）を表します。
int board[BOARD_HEIGHT][BOARD_WIDTH] = {};

// 現在操作しているブロックの種類、向き、ゲーム盤上の座標です。
int piece, rotation, pieceX, pieceY;
int nextPiece;

// プレイヤーの成績とゲームの状態です。
int score = 0;
int lines = 0;
int level = 1;
bool paused = false;

// 圧縮された形状データから、指定位置の2ビットを取り出します。
int numberFromShape(int pieceType, int pieceRotation, int bit) {
  return 3 & (shapeData[pieceType][pieceRotation] >> bit);
}

// 指定したブロックの現在の横幅を返します。
int pieceWidth(int pieceType, int pieceRotation) {
  return numberFromShape(pieceType, pieceRotation, 16) + 1;
}

// ブロックを構成する正方形（0～3番）の横方向の位置を返します。
int blockX(int pieceType, int pieceRotation, int blockNumber) {
  return numberFromShape(pieceType, pieceRotation, blockNumber * 4 + 2);
}

// ブロックを構成する正方形（0～3番）の縦方向の位置を返します。
int blockY(int pieceType, int pieceRotation, int blockNumber) {
  return numberFromShape(pieceType, pieceRotation, blockNumber * 4);
}

// 指定した場所にブロックを置けるか調べます。
// 壁・床・固定済みブロックのいずれかに重なる場合は true を返します。
bool collision(int testX, int testY, int testRotation) {
  for (int i = 0; i < 4; ++i) {
    int x = testX + blockX(piece, testRotation, i);
    int y = testY + blockY(piece, testRotation, i);
    if (x < 0 || x >= BOARD_WIDTH || y >= BOARD_HEIGHT) {
      return true;
    }
    if (y >= 0 && board[y][x] != 0) {
      return true;
    }
  }
  return false;
}

// 落下を終えたブロックをゲーム盤に書き込み、固定します。
void lockPiece() {
  for (int i = 0; i < 4; ++i) {
    int x = pieceX + blockX(piece, rotation, i);
    int y = pieceY + blockY(piece, rotation, i);
    if (y >= 0) {
      board[y][x] = piece + 1;
    }
  }
}

// 横一列がすべて埋まっている行を削除し、上の行を下へ詰めます。
// 一度に削除した行数を得点計算のために返します。
int clearLines() {
  int cleared = 0;
  for (int row = BOARD_HEIGHT - 1; row >= 0;) {
    bool full = true;
    for (int col = 0; col < BOARD_WIDTH; ++col) {
      if (board[row][col] == 0) {
        full = false;
        break;
      }
    }

    if (!full) {
      --row;
      continue;
    }

    ++cleared;
    for (int moveRow = row; moveRow > 0; --moveRow) {
      memcpy(board[moveRow], board[moveRow - 1], sizeof(board[moveRow]));
    }
    memset(board[0], 0, sizeof(board[0]));
  }
  return cleared;
}

// 消した行数に応じて得点を加算します。
// 1・2・3・4行同時消しは、それぞれ100・300・500・800点×レベルです。
// 累計10ラインごとにレベルが1上がります。
void awardLineScore(int cleared) {
  const int points[5] = {0, 100, 300, 500, 800};
  score += points[cleared] * level;
  lines += cleared;
  level = lines / 10 + 1;
}

// ターミナル上に横長の1マスを描きます。
// colour が0なら空白、それ以外なら対応する色で塗りつぶします。
void drawCell(int screenY, int screenX, int colour) {
  if (colour) {
    attron(COLOR_PAIR(colour) | A_REVERSE);
  }
  mvprintw(screenY, screenX, "  ");
  if (colour) {
    attroff(COLOR_PAIR(colour) | A_REVERSE);
  }
}

// 指定したゲーム盤のマスに、操作中のブロックがあるか調べます。
bool activePieceAt(int boardX, int boardY) {
  for (int i = 0; i < 4; ++i) {
    if (pieceX + blockX(piece, rotation, i) == boardX &&
        pieceY + blockY(piece, rotation, i) == boardY) {
      return true;
    }
  }
  return false;
}

// ゲーム盤、操作中のブロック、スコア、次のブロック、操作説明を
// まとめて画面に描画します。
void drawFrame() {
  erase();
  mvprintw(0, 1, "+--------------------+");
  for (int row = 0; row < BOARD_HEIGHT; ++row) {
    mvaddch(row + 1, 1, '|');
    for (int col = 0; col < BOARD_WIDTH; ++col) {
      int colour = board[row][col];
      if (activePieceAt(col, row)) {
        colour = piece + 1;
      }
      drawCell(row + 1, col * 2 + 2, colour);
    }
    mvaddch(row + 1, 22, '|');
  }
  mvprintw(21, 1, "+--------------------+");

  mvprintw(1, 26, "TINY TETRIS+");
  mvprintw(3, 26, "SCORE  %8d", score);
  mvprintw(4, 26, "LINES  %8d", lines);
  mvprintw(5, 26, "LEVEL  %8d", level);
  mvprintw(7, 26, "NEXT");

  for (int i = 0; i < 4; ++i) {
    int previewX = 27 + blockX(nextPiece, 0, i) * 2;
    int previewY = 9 + blockY(nextPiece, 0, i);
    drawCell(previewY, previewX, nextPiece + 1);
  }

  mvprintw(14, 26, "a/d  move");
  mvprintw(15, 26, "w    rotate");
  mvprintw(16, 26, "s    soft drop");
  mvprintw(17, 26, "SPACE hard drop");
  mvprintw(18, 26, "p    pause");
  mvprintw(19, 26, "q    quit");

  if (paused) {
    attron(A_BOLD);
    mvprintw(11, 6, "    PAUSED    ");
    attroff(A_BOLD);
  }
  refresh();
}

// NEXT欄のブロックを新しい操作対象としてゲーム盤の上部に出します。
// 出現場所がすでに埋まっていればゲームオーバーなので false を返します。
bool spawnPiece() {
  piece = nextPiece;
  nextPiece = rand() % 7;
  rotation = 0;
  pieceX = (BOARD_WIDTH - pieceWidth(piece, rotation)) / 2;
  pieceY = 0;
  return !collision(pieceX, pieceY, rotation);
}

// ブロックを固定し、ライン消去と得点計算を行ってから次を出します。
bool settleAndSpawn() {
  lockPiece();
  awardLineScore(clearLines());
  return spawnPiece();
}

// ブロックを右へ90度回転させます。
// 壁際では少し左右へずらして、回転できる位置がないか順番に試します。
void tryRotate() {
  int newRotation = (rotation + 1) % 4;
  const int kicks[] = {0, -1, 1, -2, 2};
  for (int kick : kicks) {
    if (!collision(pieceX + kick, pieceY, newRotation)) {
      pieceX += kick;
      rotation = newRotation;
      return;
    }
  }
}

// キー入力、自然落下、描画を繰り返すゲームのメインループです。
// ゲームオーバーなら true、プレイヤーが q で終了したら false を返します。
bool runGame() {
  int fallTimer = 0;
  bool running = true;

  while (running) {
    int key = getch();
    if (key == 'q') {
      return false;
    }
    if (key == 'p') {
      paused = !paused;
    }

    if (!paused) {
      if ((key == 'a' || key == KEY_LEFT) &&
          !collision(pieceX - 1, pieceY, rotation)) {
        --pieceX;
      } else if ((key == 'd' || key == KEY_RIGHT) &&
                 !collision(pieceX + 1, pieceY, rotation)) {
        ++pieceX;
      } else if (key == 'w' || key == KEY_UP) {
        tryRotate();
      } else if (key == 's' || key == KEY_DOWN) {
        if (!collision(pieceX, pieceY + 1, rotation)) {
          ++pieceY;
          ++score;
        }
      } else if (key == ' ') {
        int distance = 0;
        while (!collision(pieceX, pieceY + 1, rotation)) {
          ++pieceY;
          ++distance;
        }
        score += distance * 2;
        running = settleAndSpawn();
        fallTimer = 0;
      }

      // ループ1回は約10ミリ秒です。レベルが上がるほど、自然落下までの
      // 待ち時間を短くします（ただし最短は5ループに制限します）。
      int fallDelay = std::max(5, 35 - (level - 1) * 3);
      if (++fallTimer >= fallDelay && running) {
        fallTimer = 0;
        if (!collision(pieceX, pieceY + 1, rotation)) {
          ++pieceY;
        } else {
          running = settleAndSpawn();
        }
      }
    }

    drawFrame();
    napms(10);
  }
  return true;
}

// cursesの画面と色を準備し、ゲームを開始する入口です。
int main() {
  srand(static_cast<unsigned int>(time(nullptr)));
  initscr();
  start_color();
  use_default_colors();
  for (int i = 1; i < 8; ++i) {
    init_pair(i, i, -1);
  }

  cbreak();
  noecho();
  keypad(stdscr, true);
  nodelay(stdscr, true);
  curs_set(0);
  resizeterm(23, 48);

  nextPiece = rand() % 7;
  bool started = spawnPiece();
  bool gameOver = started && runGame();
  drawFrame();

  nodelay(stdscr, false);
  attron(A_BOLD);
  mvprintw(11, 4, gameOver ? "  GAME OVER!  " : "    GOODBYE   ");
  attroff(A_BOLD);
  mvprintw(12, 4, " Score: %6d ", score);
  mvprintw(13, 4, " Lines: %6d ", lines);
  mvprintw(15, 3, " Press any key ");
  refresh();
  getch();
  endwin();
  return 0;
}
