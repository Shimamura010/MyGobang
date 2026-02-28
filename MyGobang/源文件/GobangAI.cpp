#include "pch.h"
#include "GobangAI.h"
#include <vector>
#include <algorithm>
using namespace std;

// 生成候选点：所有空位，且周围 2 格内有棋子
void CGobangAI::GenerateMoves(int board[15][15], vector<CPoint>& moves)
{
    moves.clear();
    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (board[i][j] != 0) continue;

            // 检查周围 2 格内是否有棋子
            bool nearby = false;
            for (int dx = -2; dx <= 2; dx++)
            {
                for (int dy = -2; dy <= 2; dy++)
                {
                    if (dx == 0 && dy == 0) continue;
                    int nx = i + dx;
                    int ny = j + dy;
                    if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && board[nx][ny] != 0)
                    {
                        nearby = true;
                        break;
                    }
                }
                if (nearby) break;
            }
            if (nearby)
                moves.push_back(CPoint(i, j));
        }
    }
    // 如果棋盘为空（第一步），返回中心点
    if (moves.empty())
    {
        moves.push_back(CPoint(7, 7));
    }
}

// 评估在 (x,y) 放置 color 棋子后的局部棋型得分
int CGobangAI::EvaluatePoint(int board[15][15], int x, int y, int color)
{
    int totalScore = 0;
    for (int d = 0; d < 4; d++)
    {
        int dx = dirs[d][0];
        int dy = dirs[d][1];

        // 正向计数
        int count1 = 1; // 当前点
        int block1 = 0; // 是否被阻挡（对方棋子或边界）
        for (int i = 1; i < 5; i++)
        {
            int nx = x + i * dx, ny = y + i * dy;
            if (nx < 0 || nx >= 15 || ny < 0 || ny >= 15)
            {
                block1 = 1;
                break;
            }
            if (board[nx][ny] == color)
                count1++;
            else if (board[nx][ny] == 0)
                break;
            else // 对方棋子
            {
                block1 = 1;
                break;
            }
        }

        // 负向计数
        int count2 = 0;
        int block2 = 0;
        for (int i = 1; i < 5; i++)
        {
            int nx = x - i * dx, ny = y - i * dy;
            if (nx < 0 || nx >= 15 || ny < 0 || ny >= 15)
            {
                block2 = 1;
                break;
            }
            if (board[nx][ny] == color)
                count2++;
            else if (board[nx][ny] == 0)
                break;
            else
            {
                block2 = 1;
                break;
            }
        }

        int totalCount = count1 + count2;

        // 判断两端是否开放（端点外一格为空且未被阻挡）
        bool leftOpen = false, rightOpen = false;
        // 负向端点外一格
        int nx = x - count2 * dx, ny = y - count2 * dy;
        if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && board[nx][ny] == 0 && block2 == 0)
            leftOpen = true;
        // 正向端点外一格
        nx = x + count1 * dx; ny = y + count1 * dy;
        if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && board[nx][ny] == 0 && block1 == 0)
            rightOpen = true;

        // 根据长度和开放情况加分
        if (totalCount >= 5)
            totalScore += WIN_SCORE;
        else if (totalCount == 4)
        {
            if (leftOpen && rightOpen)
                totalScore += LIVE_FOUR;
            else if (leftOpen || rightOpen)
                totalScore += SLEEP_FOUR;
        }
        else if (totalCount == 3)
        {
            if (leftOpen && rightOpen)
                totalScore += LIVE_THREE;
            else if (leftOpen || rightOpen)
                totalScore += SLEEP_THREE;
        }
        else if (totalCount == 2)
        {
            if (leftOpen && rightOpen)
                totalScore += LIVE_TWO;
            else if (leftOpen || rightOpen)
                totalScore += SLEEP_TWO;
        }
        else if (totalCount == 1)
        {
            totalScore += ONE;
        }
    }
    return totalScore;
}

// 对候选点进行启发式排序（优先搜索好棋）
void CGobangAI::SortMoves(int board[15][15], vector<CPoint>& moves, int aiColor)
{
    vector<pair<int, CPoint>> scoredMoves;
    int opponentColor = (aiColor == 1) ? -1 : 1;

    for (auto& move : moves)
    {
        int x = move.x, y = move.y;
        int score = 0;

        // 进攻价值：评估如果下 aiColor 在此处的局部得分
        board[x][y] = aiColor;
        int offenseScore = EvaluatePoint(board, x, y, aiColor);
        board[x][y] = 0;

        // 防守价值：评估如果下 opponentColor 在此处的局部得分（即对手威胁）
        board[x][y] = opponentColor;
        int defenseScore = EvaluatePoint(board, x, y, opponentColor);
        board[x][y] = 0;

        // 综合得分：进攻 + 防守 * 防守系数
        const double DEFENSE_FACTOR = 0.8;
        score = offenseScore + (int)(defenseScore * DEFENSE_FACTOR);

        // 加上位置权重作为基础奖励
        score += posWeight[x][y] * 2;

        // 负分用于降序排序
        scoredMoves.emplace_back(-score, move);
    }

    sort(scoredMoves.begin(), scoredMoves.end(),
        [](const pair<int, CPoint>& a, const pair<int, CPoint>& b) {
            return a.first < b.first;  // 只比较 int 部分
        });
    moves.clear();
    for (auto& p : scoredMoves)
        moves.push_back(p.second);
}

// 检测组合棋型（冲四活三、双活三、双冲四）
void CGobangAI::DetectCombinationThreats(int board[15][15], int color,
    int& liveFour, int& sleepFour, int& liveThree,
    int& doubleLiveThree, int& doubleSleepFour,
    int& sleepFourLiveThree)
{
    // 重置计数
    liveFour = sleepFour = liveThree = 0;
    doubleLiveThree = doubleSleepFour = sleepFourLiveThree = 0;

    // 临时棋盘，用于模拟不同方向的棋型

    // 方法：对每个棋子，沿四个方向统计棋型（仅在起始点计数）
    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (board[i][j] != color) continue;

            for (int d = 0; d < 4; d++)
            {
                int dx = dirs[d][0];
                int dy = dirs[d][1];

                // 确保是起始点（反方向没有同色棋子）
                int px = i - dx, py = j - dy;
                if (px >= 0 && px < 15 && py >= 0 && py < 15 && board[px][py] == color)
                    continue;

                // 正向计数
                int count1 = 1;
                int block1 = 0;
                for (int k = 1; k < 5; k++)
                {
                    int nx = i + k * dx, ny = j + k * dy;
                    if (nx < 0 || nx >= 15 || ny < 0 || ny >= 15)
                    {
                        block1 = 1;
                        break;
                    }
                    if (board[nx][ny] == color)
                        count1++;
                    else if (board[nx][ny] == 0)
                        break;
                    else
                    {
                        block1 = 1;
                        break;
                    }
                }

                int totalCount = count1;
                // 判断两端开放情况（简化：只考虑正向端点）
                bool rightOpen = false;
                int nx = i + count1 * dx, ny = j + count1 * dy;
                if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && board[nx][ny] == 0 && block1 == 0)
                    rightOpen = true;

                // 判断棋型
                if (totalCount == 4)
                {
                    if (rightOpen)
                        liveFour++;
                    else
                        sleepFour++;
                }
                else if (totalCount == 3)
                {
                    if (rightOpen)
                        liveThree++;
                }
            }
        }
    }

    // 计算组合棋型
    // 冲四活三：至少一个冲四且至少一个活三
    if (sleepFour >= 1 && liveThree >= 1)
        sleepFourLiveThree = min(sleepFour, liveThree);

    // 双活三：至少两个活三
    if (liveThree >= 2)
        doubleLiveThree = liveThree / 2;

    // 双冲四：至少两个冲四
    if (sleepFour >= 2)
        doubleSleepFour = sleepFour / 2;
}

// 评估整个棋盘对某一颜色的优势（正数表示该颜色有利）
int CGobangAI::EvaluateBoard(int board[15][15], int color)
{
    int totalScore = 0;
    int opponentColor = (color == 1) ? -1 : 1;

    // 统计我方棋型
    int myLiveFour = 0, mySleepFour = 0, myLiveThree = 0;
    int myDoubleLiveThree = 0, myDoubleSleepFour = 0, mySleepFourLiveThree = 0;

    // 统计对方棋型
    int opLiveFour = 0, opSleepFour = 0, opLiveThree = 0;
    int opDoubleLiveThree = 0, opDoubleSleepFour = 0, opSleepFourLiveThree = 0;

    // 使用组合棋型检测函数
    DetectCombinationThreats(board, color, myLiveFour, mySleepFour, myLiveThree,
        myDoubleLiveThree, myDoubleSleepFour, mySleepFourLiveThree);
    DetectCombinationThreats(board, opponentColor, opLiveFour, opSleepFour, opLiveThree,
        opDoubleLiveThree, opDoubleSleepFour, opSleepFourLiveThree);

    // 统计所有方向上的基本棋型（横向、纵向、对角线）
    // 横向
    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (board[i][j] == 0) continue;
            int curColor = board[i][j];
            int sign = (curColor == color) ? 1 : -1;

            // 水平方向：j == 0 或左边不是同色时才计数（避免重复）
            if (j == 0 || board[i][j - 1] != curColor)
            {
                int len = 1;
                int leftOpen = 0, rightOpen = 0;
                // 向右数
                int k = 1;
                while (j + k < 15 && board[i][j + k] == curColor) { len++; k++; }
                // 右端点是否开放
                if (j + k < 15 && board[i][j + k] == 0) rightOpen = 1;
                // 左端点是否开放
                if (j > 0 && board[i][j - 1] == 0) leftOpen = 1;

                // 根据长度和开放情况给分
                if (len >= 5) totalScore += WIN_SCORE * sign;
                else if (len == 4)
                {
                    if (leftOpen && rightOpen) totalScore += LIVE_FOUR * sign;
                    else if (leftOpen || rightOpen) totalScore += SLEEP_FOUR * sign;
                }
                else if (len == 3)
                {
                    if (leftOpen && rightOpen) totalScore += LIVE_THREE * sign;
                    else if (leftOpen || rightOpen) totalScore += SLEEP_THREE * sign;
                }
                else if (len == 2)
                {
                    if (leftOpen && rightOpen) totalScore += LIVE_TWO * sign;
                    else if (leftOpen || rightOpen) totalScore += SLEEP_TWO * sign;
                }
                else if (len == 1)
                {
                    if (leftOpen || rightOpen) totalScore += ONE * sign;
                }
            }

            // 垂直方向：i == 0 或上边不是同色
            if (i == 0 || board[i - 1][j] != curColor)
            {
                int len = 1;
                int upOpen = 0, downOpen = 0;
                int k = 1;
                while (i + k < 15 && board[i + k][j] == curColor) { len++; k++; }
                if (i + k < 15 && board[i + k][j] == 0) downOpen = 1;
                if (i > 0 && board[i - 1][j] == 0) upOpen = 1;

                if (len >= 5) totalScore += WIN_SCORE * sign;
                else if (len == 4)
                {
                    if (upOpen && downOpen) totalScore += LIVE_FOUR * sign;
                    else if (upOpen || downOpen) totalScore += SLEEP_FOUR * sign;
                }
                else if (len == 3)
                {
                    if (upOpen && downOpen) totalScore += LIVE_THREE * sign;
                    else if (upOpen || downOpen) totalScore += SLEEP_THREE * sign;
                }
                else if (len == 2)
                {
                    if (upOpen && downOpen) totalScore += LIVE_TWO * sign;
                    else if (upOpen || downOpen) totalScore += SLEEP_TWO * sign;
                }
                else if (len == 1)
                {
                    if (upOpen || downOpen) totalScore += ONE * sign;
                }
            }

            // 主对角线（右下方向）
            if (i == 0 || j == 0 || board[i - 1][j - 1] != curColor)
            {
                int len = 1;
                int leftUpOpen = 0, rightDownOpen = 0;
                int k = 1;
                while (i + k < 15 && j + k < 15 && board[i + k][j + k] == curColor) { len++; k++; }
                if (i + k < 15 && j + k < 15 && board[i + k][j + k] == 0) rightDownOpen = 1;
                if (i > 0 && j > 0 && board[i - 1][j - 1] == 0) leftUpOpen = 1;

                if (len >= 5) totalScore += WIN_SCORE * sign;
                else if (len == 4)
                {
                    if (leftUpOpen && rightDownOpen) totalScore += LIVE_FOUR * sign;
                    else if (leftUpOpen || rightDownOpen) totalScore += SLEEP_FOUR * sign;
                }
                else if (len == 3)
                {
                    if (leftUpOpen && rightDownOpen) totalScore += LIVE_THREE * sign;
                    else if (leftUpOpen || rightDownOpen) totalScore += SLEEP_THREE * sign;
                }
                else if (len == 2)
                {
                    if (leftUpOpen && rightDownOpen) totalScore += LIVE_TWO * sign;
                    else if (leftUpOpen || rightDownOpen) totalScore += SLEEP_TWO * sign;
                }
                else if (len == 1)
                {
                    if (leftUpOpen || rightDownOpen) totalScore += ONE * sign;
                }
            }

            // 副对角线（左下方向）
            if (i == 0 || j == 14 || board[i - 1][j + 1] != curColor)
            {
                int len = 1;
                int rightUpOpen = 0, leftDownOpen = 0;
                int k = 1;
                while (i + k < 15 && j - k >= 0 && board[i + k][j - k] == curColor) { len++; k++; }
                if (i + k < 15 && j - k >= 0 && board[i + k][j - k] == 0) leftDownOpen = 1;
                if (i > 0 && j + 1 < 15 && board[i - 1][j + 1] == 0) rightUpOpen = 1;

                if (len >= 5) totalScore += WIN_SCORE * sign;
                else if (len == 4)
                {
                    if (rightUpOpen && leftDownOpen) totalScore += LIVE_FOUR * sign;
                    else if (rightUpOpen || leftDownOpen) totalScore += SLEEP_FOUR * sign;
                }
                else if (len == 3)
                {
                    if (rightUpOpen && leftDownOpen) totalScore += LIVE_THREE * sign;
                    else if (rightUpOpen || leftDownOpen) totalScore += SLEEP_THREE * sign;
                }
                else if (len == 2)
                {
                    if (rightUpOpen && leftDownOpen) totalScore += LIVE_TWO * sign;
                    else if (rightUpOpen || leftDownOpen) totalScore += SLEEP_TWO * sign;
                }
                else if (len == 1)
                {
                    if (rightUpOpen || leftDownOpen) totalScore += ONE * sign;
                }
            }
        }
    }

    // 添加组合棋型加分（我方加分，对方减分）
    totalScore += mySleepFourLiveThree * SLEEP_FOUR_LIVE_THREE;
    totalScore += myDoubleLiveThree * DOUBLE_LIVE_THREE;
    totalScore += myDoubleSleepFour * DOUBLE_SLEEP_FOUR;

    totalScore -= opSleepFourLiveThree * SLEEP_FOUR_LIVE_THREE;
    totalScore -= opDoubleLiveThree * DOUBLE_LIVE_THREE;
    totalScore -= opDoubleSleepFour * DOUBLE_SLEEP_FOUR;

    // 位置权重加分
    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (board[i][j] == color)
                totalScore += posWeight[i][j];
            else if (board[i][j] == opponentColor)
                totalScore -= posWeight[i][j];
        }
    }

    return totalScore;
}

// Alpha-Beta 搜索
int CGobangAI::AlphaBeta(int board[15][15], int depth, int alpha, int beta, bool isMax, int aiColor)
{
    // 如果深度为0，返回当前局面评估值
    if (depth == 0)
    {
        return EvaluateBoard(board, aiColor);
    }

    vector<CPoint> moves;
    GenerateMoves(board, moves);
    if (moves.empty())
        return EvaluateBoard(board, aiColor); // 无空位，平局局面

    // 对走法进行启发式排序
    SortMoves(board, moves, aiColor);

    if (isMax) // AI 节点
    {
        int maxEval = -10000000;
        for (auto& move : moves)
        {
            int x = move.x, y = move.y;
            board[x][y] = aiColor;
            int eval = AlphaBeta(board, depth - 1, alpha, beta, false, aiColor);
            board[x][y] = 0;
            if (eval > maxEval)
                maxEval = eval;
            if (eval > alpha)
                alpha = eval;
            if (beta <= alpha)
                break; // 剪枝
        }
        return maxEval;
    }
    else // 对手节点
    {
        int minEval = 10000000;
        int opponentColor = (aiColor == 1) ? -1 : 1;
        for (auto& move : moves)
        {
            int x = move.x, y = move.y;
            board[x][y] = opponentColor;
            int eval = AlphaBeta(board, depth - 1, alpha, beta, true, aiColor);
            board[x][y] = 0;
            if (eval < minEval)
                minEval = eval;
            if (eval < beta)
                beta = eval;
            if (beta <= alpha)
                break;
        }
        return minEval;
    }
}

// 对外接口：获取 AI 最佳落子
CPoint CGobangAI::GetNextMove(int board[15][15], int aiColor)
{
    // 检查棋盘是否为空（AI先手），直接下中心
    bool isEmpty = true;
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 15; j++)
            if (board[i][j] != 0) { isEmpty = false; break; }
    if (isEmpty)
        return CPoint(7, 7);

    vector<CPoint> moves;
    GenerateMoves(board, moves);
    SortMoves(board, moves, aiColor); // 先排序，让搜索优先探索好棋

    int bestScore = -10000000;
    CPoint bestMove = moves[0];

    for (auto& move : moves)
    {
        int x = move.x, y = move.y;
        board[x][y] = aiColor;
        int score = AlphaBeta(board, MAX_DEPTH - 1, -10000000, 10000000, false, aiColor);
        board[x][y] = 0;

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = move;
        }
    }
    return bestMove;
}