#pragma once
#include <vector>
#include <algorithm>
using namespace std;

class CGobangAI
{
public:
    CPoint GetNextMove(int board[15][15], int aiColor);

private:
    int EvaluatePoint(int board[15][15], int x, int y, int color);  // 评估在 (x,y) 放置 color 棋子后的局部棋型得分

    // 评估整个棋盘对某一颜色的优势（正数表示该颜色有利）
    int EvaluateBoard(int board[15][15], int color);

    // Alpha-Beta 搜索
    int AlphaBeta(int board[15][15], int depth, int alpha, int beta, bool isMax, int aiColor);

    // 生成候选落子位置（只考虑有棋子邻近的区域）
    void GenerateMoves(int board[15][15], vector<CPoint>& moves);

    // 对候选点进行启发式排序（优先搜索好棋）
    void SortMoves(int board[15][15], vector<CPoint>& moves, int aiColor);

    // 方向向量
    const int dirs[4][2] = { {1,0}, {0,1}, {1,1}, {1,-1} };

    // 棋型权值
    const int WIN_SCORE = 1000000;  // 连五
    const int LIVE_FOUR = 100000;   // 活四
    const int SLEEP_FOUR = 10000;    // 冲四
    const int SLEEP_FOUR_LIVE_THREE = 80000; // 冲四活三（必胜型）
    const int DOUBLE_LIVE_THREE = 60000;   // 双活三（必胜型）
    const int DOUBLE_SLEEP_FOUR = 50000;   // 双冲四
    const int LIVE_THREE = 10000;    // 活三
    const int SLEEP_THREE = 1000;     // 眠三
    const int LIVE_TWO = 500;      // 活二
    const int SLEEP_TWO = 100;      // 眠二
    const int ONE = 10;       // 单子

    // 位置权重数组（中心区域更高）
    const int posWeight[15][15] = {
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {0,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
        {0,1,2,2,2,2,2,2,2,2,2,2,2,1,0},
        {0,1,2,3,3,3,3,3,3,3,3,3,2,1,0},
        {0,1,2,3,4,4,4,4,4,4,4,3,2,1,0},
        {0,1,2,3,4,5,5,5,5,5,4,3,2,1,0},
        {0,1,2,3,4,5,6,6,6,5,4,3,2,1,0},
        {0,1,2,3,4,5,6,7,6,5,4,3,2,1,0},
        {0,1,2,3,4,5,6,6,6,5,4,3,2,1,0},
        {0,1,2,3,4,5,5,5,5,5,4,3,2,1,0},
        {0,1,2,3,4,4,4,4,4,4,4,3,2,1,0},
        {0,1,2,3,3,3,3,3,3,3,3,3,2,1,0},
        {0,1,2,2,2,2,2,2,2,2,2,2,2,1,0},
        {0,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
        {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
    };

    void DetectCombinationThreats(int board[15][15], int color,
        int& liveFour, int& sleepFour, int& liveThree,
        int& doubleLiveThree, int& doubleSleepFour,
        int& sleepFourLiveThree);

    // 搜索深度
    const int MAX_DEPTH = 3;
};