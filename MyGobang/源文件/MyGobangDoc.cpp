#include "pch.h"
#include "MyGobang.h"
#include "MyGobangDoc.h"
#include <vector>
#include "GobangAI.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CMyGobangDoc, CDocument)

BEGIN_MESSAGE_MAP(CMyGobangDoc, CDocument)
END_MESSAGE_MAP()

CMyGobangDoc::CMyGobangDoc() noexcept
{
    InitGame();
    m_bReplayMode = false;
    m_bDraw = false;
    m_replayStep = 0;
    memset(m_replayBoard, 0, sizeof(m_replayBoard));

    LoadReplayList();  // 加载历史复盘记录

    m_gameMode = MODE_PVP;          // 默认人人对战
    m_bPlayerFirst = true;           // 默认玩家先手（仅在PVE时有效）
}

CMyGobangDoc::~CMyGobangDoc()
{
    SaveReplayList();  // 保存复盘记录
}

BOOL CMyGobangDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument())
        return FALSE;

    InitGame();
    return TRUE;
}

bool CMyGobangDoc::IsPlayerTurn() const
{
    if (m_gameMode == MODE_PVP) return true; // 人人模式，任何人都可以走，但实际由鼠标消息统一处理
    // PVE
    if (m_bPlayerFirst)
        // 玩家先手：玩家执白，当前是白回合则玩家走
        return (m_bWhiteTurn == true);
    else
        // AI先手：AI执白，玩家执黑，当前是黑回合则玩家走
        return (m_bWhiteTurn == false);
}

void CMyGobangDoc::Serialize(CArchive& ar)
{
    if (ar.IsStoring())
    {
        // 保存：棋盘数据
        for (int i = 0; i < 15; i++)
            for (int j = 0; j < 15; j++)
                ar << m_board[i][j];

        // 保存：落子历史数量+内容
        int nCount = (int)m_moveHistory.size();
        ar << nCount;
        for (int i = 0; i < nCount; i++)
            ar << m_moveHistory[i].x << m_moveHistory[i].y;

        // 保存：当前回合、胜利标志
        ar << m_bWhiteTurn << m_bBlackWin << m_bWhiteWin;
    }
    else
    {
        // 加载：棋盘数据
        for (int i = 0; i < 15; i++)
            for (int j = 0; j < 15; j++)
                ar >> m_board[i][j];

        // 加载：落子历史
        m_moveHistory.clear();
        int nCount;
        ar >> nCount;
        for (int i = 0; i < nCount; i++)
        {
            CPoint pt;
            ar >> pt.x >> pt.y;
            m_moveHistory.push_back(pt);
        }

        // 加载：当前回合、胜利标志
        ar >> m_bWhiteTurn >> m_bBlackWin >> m_bWhiteWin;

        // 通知所有视图更新显示
        UpdateAllViews(NULL);
    }
}

void CMyGobangDoc::InitGame()
{
    memset(m_board, 0, sizeof(m_board)); // 清空棋盘
    m_moveHistory.clear();                // 清空落子历史
    m_bBlackWin = m_bWhiteWin = false;   // 重置胜利标志
    m_bWhiteTurn = true;                  // 白棋先手
    m_bDraw = false;
}

void CMyGobangDoc::AddCurrentGameToReplay()
{
    GameRecord record;
    record.time = CTime::GetCurrentTime();

    if (m_bBlackWin)
        record.result = _T("黑胜");
    else if (m_bWhiteWin)
        record.result = _T("白胜");
    else
        record.result = _T("未完成");

    record.moves = m_moveHistory;

    m_replayList.push_back(record);
    if (m_replayList.size() > 5)
        m_replayList.pop_front();

    SaveReplayList();  // 立即保存到文件
}

void CMyGobangDoc::SetReplayGame(int index)
{
    if (index < 0 || index >= (int)m_replayList.size())
        return;

    auto it = m_replayList.begin();
    std::advance(it, index);

    m_replayMoves = it->moves;
    m_replayStep = 0;
    m_bReplayMode = true;

    memset(m_replayBoard, 0, sizeof(m_replayBoard));

    UpdateAllViews(NULL);
}

void CMyGobangDoc::ReplayStepTo(int step)
{
    if (!m_bReplayMode || step < 0 || step >(int)m_replayMoves.size())
        return;

    m_replayStep = step;

    memset(m_replayBoard, 0, sizeof(m_replayBoard));
    for (int i = 0; i < step; i++)
    {
        CPoint pt = m_replayMoves[i];
        // 白棋先手，所以第0步白棋(-1)，第1步黑棋(1)，第2步白棋...
        if (i % 2 == 0)
            m_replayBoard[pt.x][pt.y] = -1; // 白棋
        else
            m_replayBoard[pt.x][pt.y] = 1;  // 黑棋
    }

    UpdateAllViews(NULL);
}

#ifdef SHARED_HANDLERS
void CMyGobangDoc::InitializeSearchContent()
{
    CString strSearchContent;
    SetSearchContent(strSearchContent);
}

void CMyGobangDoc::SetSearchContent(const CString& value)
{
    if (value.IsEmpty())
    {
        m_strSearchContent.Format(_T("%s"), (LPCTSTR)value);
    }
    else
    {
        m_strSearchContent.Format(_T(" - %s"), (LPCTSTR)value);
    }
}

void CMyGobangDoc::OnDrawThumbnail(CDC& dc, LPRECT lprcBounds)
{
    dc.FillSolidRect(lprcBounds, ::GetSysColor(COLOR_WINDOW));
}

#endif

void CMyGobangDoc::SaveReplayList()
{
    TCHAR szPath[MAX_PATH];
    GetModuleFileName(NULL, szPath, MAX_PATH);
    CString strPath = szPath;
    int pos = strPath.ReverseFind('\\');
    strPath = strPath.Left(pos + 1) + _T("replay.dat");

    CFile file;
    if (!file.Open(strPath, CFile::modeCreate | CFile::modeWrite))
        return;

    CArchive ar(&file, CArchive::store);

    int nCount = (int)m_replayList.size();
    ar << nCount;

    for (auto& record : m_replayList)
    {
        // 保存时间作为 __time64_t 整数
        __time64_t t = record.time.GetTime();
        ar << t;

        ar << record.result;

        int nMoveCount = (int)record.moves.size();
        ar << nMoveCount;

        for (auto& pt : record.moves)
        {
            ar << pt.x << pt.y;
        }
    }

    ar.Close();
    file.Close();
}

void CMyGobangDoc::LoadReplayList()
{
    TCHAR szPath[MAX_PATH];
    GetModuleFileName(NULL, szPath, MAX_PATH);
    CString strPath = szPath;
    int pos = strPath.ReverseFind('\\');
    strPath = strPath.Left(pos + 1) + _T("replay.dat");

    CFile file;
    if (!file.Open(strPath, CFile::modeRead))
        return;

    CArchive ar(&file, CArchive::load);

    m_replayList.clear();

    int nCount;
    ar >> nCount;

    for (int i = 0; i < nCount; i++)
    {
        GameRecord record;

        // 从整数恢复时间
        __time64_t t;
        ar >> t;
        record.time = CTime(t);

        ar >> record.result;

        int nMoveCount;
        ar >> nMoveCount;

        for (int j = 0; j < nMoveCount; j++)
        {
            CPoint pt;
            ar >> pt.x >> pt.y;
            record.moves.push_back(pt);
        }

        m_replayList.push_back(record);
    }

    ar.Close();
    file.Close();
}