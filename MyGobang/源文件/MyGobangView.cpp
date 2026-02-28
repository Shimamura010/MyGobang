#include "pch.h"
#include "Resource.h"
#include "MyGobang.h"
#include "MyGobangDoc.h"
#include "MyGobangView.h"
#include "MainFrm.h"
#include "CReplayDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CMyGobangView, CView)

BEGIN_MESSAGE_MAP(CMyGobangView, CView)
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONUP()
    ON_WM_SIZE()                       // 添加窗口大小变化消息
    ON_COMMAND(ID_NEW_GAME, &CMyGobangView::OnNewGame)
    ON_COMMAND(ID_ROLLBACK, &CMyGobangView::OnRollback)
    ON_COMMAND(ID_OPTIONS, &CMyGobangView::OnOptions)
    ON_COMMAND(ID_REPLAY, &CMyGobangView::OnReplay)
    ON_COMMAND(ID_MODE_PVP, &CMyGobangView::OnModePvp)
    ON_COMMAND(ID_MODE_PVE_PLAYER_FIRST, &CMyGobangView::OnModePvePlayerFirst)
    ON_COMMAND(ID_MODE_PVE_AI_FIRST, &CMyGobangView::OnModePveAiFirst)
    ON_UPDATE_COMMAND_UI(ID_MODE_PVP, &CMyGobangView::OnUpdateModePvp)
    ON_UPDATE_COMMAND_UI(ID_MODE_PVE_PLAYER_FIRST, &CMyGobangView::OnUpdateModePvePlayerFirst)
    ON_UPDATE_COMMAND_UI(ID_MODE_PVE_AI_FIRST, &CMyGobangView::OnUpdateModePveAiFirst)
    ON_MESSAGE(WM_AI_MOVE, OnAIMove)
END_MESSAGE_MAP()

CMyGobangView::CMyGobangView() noexcept
{
    m_nBgMode = BG_GREEN;              // 默认绿色背景
    // 初始化棋盘参数
    m_nGridSize = 40;
    m_nBoardStartX = 40;
    m_nBoardStartY = 40;
    m_nChessRadius = 15;
}

BOOL CMyGobangView::OnEraseBkgnd(CDC* pDC)
{
    return TRUE;
}

CMyGobangView::~CMyGobangView()
{
}

BOOL CMyGobangView::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

void CMyGobangView::OnInitialUpdate()
{
    CView::OnInitialUpdate();

    // 触发一次 OnSize 以初始化棋盘参数
    CRect rect;
    GetClientRect(&rect);
    OnSize(0, rect.Width(), rect.Height());
}

void CMyGobangView::OnSize(UINT nType, int cx, int cy)
{
    CView::OnSize(nType, cx, cy);

    if (cx > 0 && cy > 0)
    {
        // 取窗口较小的一边作为棋盘边长（留出边距）
        int boardSize = min(cx, cy) - 40; // 留20像素边距
        if (boardSize < 200) boardSize = 200; // 最小尺寸

        // 格子大小 = 棋盘边长 / 14（因为有15个格子，间距14个）
        m_nGridSize = boardSize / 14;
        if (m_nGridSize < 20) m_nGridSize = 20;

        // 计算棋盘实际占用的总宽度/高度
        int boardWidth = 14 * m_nGridSize;
        int boardHeight = 14 * m_nGridSize;

        // 让棋盘在窗口内居中
        m_nBoardStartX = (cx - boardWidth) / 2;
        m_nBoardStartY = (cy - boardHeight) / 2;

        // 棋子半径
        m_nChessRadius = m_nGridSize * 2 / 5; // 大约0.4倍格子大小
        if (m_nChessRadius < 8) m_nChessRadius = 8;
    }
}

void CMyGobangView::OnDraw(CDC* pDC)
{
    CMyGobangDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);
    if (!pDoc) return;

    CRect rect;
    GetClientRect(&rect);

    CDC memDC;
    CBitmap memBitmap;
    memDC.CreateCompatibleDC(pDC);
    memBitmap.CreateCompatibleBitmap(pDC, rect.Width(), rect.Height());
    CBitmap* pOldBitmap = memDC.SelectObject(&memBitmap);

    // 纯色背景
    COLORREF bgColors[] = { RGB(0, 255, 0), RGB(0, 0, 255), RGB(255, 255, 0) };
    int index = 0;
    if (m_nBgMode == BG_GREEN) index = 0;
    else if (m_nBgMode == BG_BLUE) index = 1;
    else if (m_nBgMode == BG_YELLOW) index = 2;
    memDC.FillSolidRect(rect, bgColors[index]);

    // 绘制棋盘和棋子
    DrawBoard(&memDC);
    DrawChess(&memDC);

    pDC->BitBlt(0, 0, rect.Width(), rect.Height(), &memDC, 0, 0, SRCCOPY);

    memDC.SelectObject(pOldBitmap);
    // memBitmap 和 memDC 会在函数结束时自动释放，DeleteObject 可省略
}

void CMyGobangView::DrawBoard(CDC* pDC)
{
    CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
    CPen* pOldPen = pDC->SelectObject(&pen);

    // 画15×15网格
    for (int i = 0; i < 15; i++)
    {
        int x = m_nBoardStartX + i * m_nGridSize;
        int y = m_nBoardStartY + i * m_nGridSize;

        // 画水平线
        pDC->MoveTo(m_nBoardStartX, y);
        pDC->LineTo(m_nBoardStartX + 14 * m_nGridSize, y);

        // 画垂直线
        pDC->MoveTo(x, m_nBoardStartY);
        pDC->LineTo(x, m_nBoardStartY + 14 * m_nGridSize);
    }

    // 绘制星位
    CBrush starBrush(RGB(0, 0, 0));
    CBrush* pOldBrush = pDC->SelectObject(&starBrush);
    int starPos[5][2] = { {3,3}, {11,3}, {7,7}, {3,11}, {11,11} };
    for (int i = 0; i < 5; i++)
    {
        int x = m_nBoardStartX + starPos[i][0] * m_nGridSize;
        int y = m_nBoardStartY + starPos[i][1] * m_nGridSize;
        pDC->Ellipse(x - 3, y - 3, x + 3, y + 3);
    }

    pDC->SelectObject(pOldBrush);
    pDC->SelectObject(pOldPen);
}


void CMyGobangView::DrawChess(CDC* pDC)
{
    CMyGobangDoc* pDoc = GetDocument();

    // 创建画刷
    CBrush blackBrush(RGB(0, 0, 0));
    CBrush whiteBrush(RGB(255, 255, 255));
    CBrush* pOldBrush;

    // 决定使用哪个棋盘数据
    int (*pBoard)[15] = pDoc->m_bReplayMode ? pDoc->m_replayBoard : pDoc->m_board;

    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 15; j++)
        {
            if (pBoard[i][j] != 0)
            {
                // 计算棋子中心点坐标
                int centerX = m_nBoardStartX + i * m_nGridSize;
                int centerY = m_nBoardStartY + j * m_nGridSize;

                // 计算左上角坐标（用于绘制圆的外接矩形）
                int left = centerX - m_nChessRadius;
                int top = centerY - m_nChessRadius;
                int right = centerX + m_nChessRadius;
                int bottom = centerY + m_nChessRadius;

                // 选择画刷
                pOldBrush = pDC->SelectObject(pBoard[i][j] == 1 ? &blackBrush : &whiteBrush);

                // 绘制圆形棋子
                pDC->Ellipse(left, top, right, bottom);

                // 恢复画刷
                pDC->SelectObject(pOldBrush);
            }
        }
    }
}

void CMyGobangView::UpdateStatusBar()
{
    CMyGobangDoc* pDoc = GetDocument();
    if (!pDoc) return;

    CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
    if (!pFrame) return;

    CStatusBar& statusBar = pFrame->GetStatusBar();

    CString strPlayer, strStatus;

    if (pDoc->m_bDraw)
    {
        strPlayer = _T("平局");
        strStatus = _T("游戏结束");
    }
    else if (pDoc->m_bBlackWin || pDoc->m_bWhiteWin)
    {
        if (pDoc->m_bBlackWin)
            strPlayer = _T("黑方胜利！");
        else
            strPlayer = _T("白方胜利！");
        strStatus = _T("游戏结束");
    }
    else
    {
        if (pDoc->m_gameMode == CMyGobangDoc::MODE_PVP)
        {
            strPlayer = pDoc->m_bWhiteTurn ? _T("白方回合") : _T("黑方回合");
            strStatus = _T("人人对战");
        }
        else // PVE
        {
            if (pDoc->IsPlayerTurn())
                strPlayer = _T("玩家回合");
            else
                strPlayer = _T("AI思考中...");
            strStatus = pDoc->m_bPlayerFirst ? _T("人机(玩家先手)") : _T("人机(AI先手)");
        }
    }

    statusBar.SetPaneText(statusBar.CommandToIndex(IDS_PLAYER), strPlayer);
    statusBar.SetPaneText(statusBar.CommandToIndex(IDS_STATUS), strStatus);
}

void CMyGobangView::OnLButtonUp(UINT nFlags, CPoint point)
{
    CMyGobangDoc* pDoc = GetDocument();
    ASSERT_VALID(pDoc);

    if (pDoc->m_bReplayMode || pDoc->m_bBlackWin || pDoc->m_bWhiteWin || pDoc->m_bDraw)
    {
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    // 复盘模式或游戏已结束，禁止落子
    if (pDoc->m_bReplayMode || pDoc->m_bBlackWin || pDoc->m_bWhiteWin)
    {
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    // 如果是人机模式，且当前不是玩家回合，则忽略点击
    if (pDoc->m_gameMode == CMyGobangDoc::MODE_PVE && !pDoc->IsPlayerTurn())
    {
        // 可以提示一下，或者忽略
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    // 坐标转换（和原来一样）
    int i = (point.x - m_nBoardStartX + m_nGridSize / 2) / m_nGridSize;
    int j = (point.y - m_nBoardStartY + m_nGridSize / 2) / m_nGridSize;

    if (i < 0 || i >= 15 || j < 0 || j >= 15 || pDoc->m_board[i][j] != 0)
    {
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    // 执行落子
    int color = pDoc->m_bWhiteTurn ? -1 : 1; // 白棋-1，黑棋1
    pDoc->m_board[i][j] = color;
    pDoc->m_moveHistory.push_back(CPoint(i, j));
    pDoc->m_bWhiteTurn = !pDoc->m_bWhiteTurn;

    // 检查胜负
    if (CheckWin(i, j))
    {
        CString msg = (color == 1) ? _T("黑棋获胜！") : _T("白棋获胜！");
        MessageBox(msg, _T("游戏结束"), MB_OK);
        if (color == 1)
            pDoc->m_bBlackWin = true;
        else
            pDoc->m_bWhiteWin = true;
        pDoc->AddCurrentGameToReplay();
        Invalidate();
        UpdateStatusBar();
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    if (CheckDraw())
    {
        pDoc->m_bDraw = true;
        MessageBox(_T("棋盘已满，平局！"), _T("游戏结束"), MB_OK);
        pDoc->AddCurrentGameToReplay(); // 如果需要记录平局
        Invalidate();
        UpdateStatusBar();
        CView::OnLButtonUp(nFlags, point);
        return;
    }

    Invalidate();
    UpdateStatusBar();

    // 如果是人机模式且游戏未结束，则触发AI走棋
    if (pDoc->m_gameMode == CMyGobangDoc::MODE_PVE && !pDoc->m_bBlackWin && !pDoc->m_bWhiteWin)
    {
        // 用PostMessage异步调用AI，防止递归
        PostMessage(WM_AI_MOVE);
    }

    CView::OnLButtonUp(nFlags, point);
}

bool CMyGobangView::CheckWin(int x, int y)
{
    CMyGobangDoc* pDoc = GetDocument();
    int color = pDoc->m_board[x][y];
    int dirs[4][2] = { {1, 0}, {0, 1}, {1, 1}, {1, -1} };

    for (int d = 0; d < 4; d++)
    {
        int count = 1;
        for (int i = 1; i < 5; i++)
        {
            int nx = x + dirs[d][0] * i;
            int ny = y + dirs[d][1] * i;
            if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && pDoc->m_board[nx][ny] == color)
                count++;
            else break;
        }
        for (int i = 1; i < 5; i++)
        {
            int nx = x - dirs[d][0] * i;
            int ny = y - dirs[d][1] * i;
            if (nx >= 0 && nx < 15 && ny >= 0 && ny < 15 && pDoc->m_board[nx][ny] == color)
                count++;
            else break;
        }
        if (count >= 5) return true;
    }
    return false;
}

void CMyGobangView::OnNewGame()
{
    CMyGobangDoc* pDoc = GetDocument();
    pDoc->InitGame(); // 设置 m_bWhiteTurn = true (白先)

    // 如果是人机模式且AI先手（AI执白），则立即触发AI走棋
    if (pDoc->m_gameMode == CMyGobangDoc::MODE_PVE && !pDoc->m_bPlayerFirst)
    {
        // AI先手：AI是白棋，当前 m_bWhiteTurn = true，正是AI回合
        PostMessage(WM_AI_MOVE);
    }

    UpdateStatusBar();
    Invalidate();
}

void CMyGobangView::OnRollback()
{
    CMyGobangDoc* pDoc = GetDocument();

    if (pDoc->m_gameMode == CMyGobangDoc::MODE_PVE)
    {
        MessageBox(_T("人机模式暂不支持悔棋"), _T("提示"), MB_OK);
        return;
    }

    // 如果游戏已经结束，不能悔棋
    if (pDoc->m_bBlackWin || pDoc->m_bWhiteWin)
    {
        MessageBox(_T("游戏已结束，不能悔棋"), _T("提示"), MB_OK);
        return;
    }

    if (pDoc->m_moveHistory.empty()) return;

    CPoint lastMove = pDoc->m_moveHistory.back();
    pDoc->m_moveHistory.pop_back();
    pDoc->m_board[lastMove.x][lastMove.y] = 0;
    pDoc->m_bWhiteTurn = !pDoc->m_bWhiteTurn;
    pDoc->m_bBlackWin = pDoc->m_bWhiteWin = false;
    UpdateStatusBar();
    Invalidate();
}

void CMyGobangView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
    // 文档内容已更新，重新计算窗口布局（确保棋盘参数正确）
    CRect rect;
    GetClientRect(&rect);
    OnSize(0, rect.Width(), rect.Height());
    Invalidate();
}

void CMyGobangView::OnModePvp()
{
    CMyGobangDoc* pDoc = GetDocument();
    pDoc->m_gameMode = CMyGobangDoc::MODE_PVP;
    // 如果当前有对局，可以重置游戏（或者让用户自己点新建）
    // 这里建议直接重置游戏，避免模式混乱
    OnNewGame();
}

void CMyGobangView::OnModePvePlayerFirst()
{
    CMyGobangDoc* pDoc = GetDocument();
    pDoc->m_gameMode = CMyGobangDoc::MODE_PVE;
    pDoc->m_bPlayerFirst = true; // 玩家先手
    OnNewGame();
}

void CMyGobangView::OnModePveAiFirst()
{
    CMyGobangDoc* pDoc = GetDocument();
    pDoc->m_gameMode = CMyGobangDoc::MODE_PVE;
    pDoc->m_bPlayerFirst = false; // AI先手
    OnNewGame();
}

// 更新UI，打钩当前模式
void CMyGobangView::OnUpdateModePvp(CCmdUI* pCmdUI)
{
    CMyGobangDoc* pDoc = GetDocument();
    pCmdUI->SetCheck(pDoc->m_gameMode == CMyGobangDoc::MODE_PVP ? 1 : 0);
}

void CMyGobangView::OnUpdateModePvePlayerFirst(CCmdUI* pCmdUI)
{
    CMyGobangDoc* pDoc = GetDocument();
    pCmdUI->SetCheck(pDoc->m_gameMode == CMyGobangDoc::MODE_PVE && pDoc->m_bPlayerFirst ? 1 : 0);
}

void CMyGobangView::OnUpdateModePveAiFirst(CCmdUI* pCmdUI)
{
    CMyGobangDoc* pDoc = GetDocument();
    pCmdUI->SetCheck(pDoc->m_gameMode == CMyGobangDoc::MODE_PVE && !pDoc->m_bPlayerFirst ? 1 : 0);
}

LRESULT CMyGobangView::OnAIMove(WPARAM wParam, LPARAM lParam)
{
    CMyGobangDoc* pDoc = GetDocument();
    if (!pDoc) return 0;

    if (pDoc->m_bBlackWin || pDoc->m_bWhiteWin || pDoc->m_bDraw)
        return 0;

    // 再次检查游戏是否结束
    if (pDoc->m_bBlackWin || pDoc->m_bWhiteWin)
        return 0;
    if (pDoc->m_gameMode != CMyGobangDoc::MODE_PVE)
        return 0;
    // 判断是否轮到AI走棋（即不是玩家回合）
    if (pDoc->IsPlayerTurn())
        return 0; // 玩家回合，不应该AI走

    // 确定AI颜色：如果玩家先手，则AI为黑(1)；如果AI先手，则AI为白(-1)
    int aiColor;
    if (pDoc->m_bPlayerFirst)
        aiColor = 1; // AI黑棋
    else
        aiColor = -1; // AI白棋

    // 调用AI获取落子
    CPoint aiMove = pDoc->m_ai.GetNextMove(pDoc->m_board, aiColor);
    if (aiMove.x == -1) // 无空位，平局
    {
        MessageBox(_T("棋盘已满，平局"), _T("游戏结束"), MB_OK);
        return 0;
    }

    // 落子
    pDoc->m_board[aiMove.x][aiMove.y] = aiColor;
    pDoc->m_moveHistory.push_back(aiMove);
    pDoc->m_bWhiteTurn = !pDoc->m_bWhiteTurn;

    // 检查胜负
    if (CheckWin(aiMove.x, aiMove.y))
    {
        CString msg = (aiColor == 1) ? _T("黑棋获胜！") : _T("白棋获胜！");
        MessageBox(msg, _T("游戏结束"), MB_OK);
        if (aiColor == 1)
            pDoc->m_bBlackWin = true;
        else
            pDoc->m_bWhiteWin = true;
        pDoc->AddCurrentGameToReplay();
    }
    else
    {
        // 检查平局
        if (CheckDraw())
        {
            pDoc->m_bDraw = true;
            MessageBox(_T("棋盘已满，平局！"), _T("游戏结束"), MB_OK);
            pDoc->AddCurrentGameToReplay();
            Invalidate();
            UpdateStatusBar();
            return 0;
        }
    }

    Invalidate();
    UpdateStatusBar();

    // 游戏未结束，且仍然是对手回合（现在是玩家回合），不需要再次触发AI，等待鼠标点击即可
    return 0;
}

void CMyGobangView::OnOptions()
{
    // 循环切换背景模式（0,1,2）
    m_nBgMode = (BgMode)((m_nBgMode + 1) % 3);
    Invalidate();
}

BOOL CMyGobangView::OnPreparePrinting(CPrintInfo* pInfo)
{
    return DoPreparePrinting(pInfo);
}

void CMyGobangView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
}

void CMyGobangView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
}

void CMyGobangView::OnReplay()
{
    CMyGobangDoc* pDoc = GetDocument();
    if (!pDoc) return;

    // 如果复盘列表为空，提示
    if (pDoc->m_replayList.empty())
    {
        MessageBox(_T("没有可复盘的记录，请先完成一局游戏。"), _T("提示"), MB_OK);
        return;
    }

    CReplayDlg dlg;
    dlg.m_pDoc = pDoc;
    dlg.DoModal();
}

bool CMyGobangView::CheckDraw()
{
    CMyGobangDoc* pDoc = GetDocument();
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 15; j++)
            if (pDoc->m_board[i][j] == 0)
                return false; // 还有空位
    return true; // 棋盘满了
}


#ifdef _DEBUG
CMyGobangDoc* CMyGobangView::GetDocument() const
{
    ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CMyGobangDoc)));
    return (CMyGobangDoc*)m_pDocument;
}


#endif