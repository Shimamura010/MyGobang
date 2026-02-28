#pragma once
#include <vector>
#include <list>
#include <atltime.h>  // 用于 CTime
#include "GobangAI.h"

struct GameRecord
{
    CTime time;                     // 对局结束时间
    CString result;                 // 结果（黑胜/白胜）
    std::vector<CPoint> moves;      // 落子序列（按顺序）
};

class CMyGobangDoc : public CDocument
{
protected:
    CMyGobangDoc() noexcept;
    DECLARE_DYNCREATE(CMyGobangDoc)

public:
    int m_board[15][15];          // 棋盘数据：0=空，1=黑，-1=白
    std::vector<CPoint> m_moveHistory; // 落子历史（用于多步悔棋）
    bool m_bBlackWin, m_bWhiteWin;     // 胜利标志
    bool m_bWhiteTurn;                 // 当前是否白棋回合
    void SaveReplayList();      // 保存复盘列表到文件
    void LoadReplayList();      // 从文件加载复盘列表
    std::list<GameRecord> m_replayList;
    bool m_bReplayMode;
    int m_replayBoard[15][15];
    int m_replayStep;
    std::vector<CPoint> m_replayMoves;
    enum GameMode { MODE_PVP, MODE_PVE } m_gameMode;
    bool m_bPlayerFirst;      // 人机模式中玩家是否先手（true=玩家先手，false=AI先手）
    CGobangAI m_ai;
    bool m_bDraw;   // 平局标志

    bool IsPlayerTurn() const;

    void InitGame(); // 初始化游戏

public:
    void AddCurrentGameToReplay();      // 将当前对局加入复盘列表
    void SetReplayGame(int index);      // 设置要复盘的局（通过列表索引）
    void ReplayStepTo(int step);        // 跳转到指定步数
    virtual BOOL OnNewDocument();
    virtual void Serialize(CArchive& ar);
#ifdef SHARED_HANDLERS
    virtual void InitializeSearchContent();
    virtual void OnDrawThumbnail(CDC& dc, LPRECT lprcBounds);
#endif

protected:
    virtual ~CMyGobangDoc();

#ifdef SHARED_HANDLERS
    void SetSearchContent(const CString& value);
#endif

    DECLARE_MESSAGE_MAP()
};