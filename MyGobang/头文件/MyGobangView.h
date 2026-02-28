#pragma once

// 前置声明
class CMyGobangDoc;
class CMainFrame;

class CMyGobangView : public CView
{
    // 枚举背景模式
    enum BgMode {
        BG_GREEN = 0,
        BG_BLUE,
        BG_YELLOW
    };

protected:
    CMyGobangView() noexcept;
    DECLARE_DYNCREATE(CMyGobangView)
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnReplay();

public:
    CMyGobangDoc* GetDocument() const;
    void UpdateStatusBar();
    virtual ~CMyGobangView(); 
    bool CheckWin(int x, int y);
    bool CheckDraw();

private:
    BgMode m_nBgMode;             // 背景模式
    int m_nGridSize;               // 格子大小（动态计算）
    int m_nBoardStartX;            // 棋盘起点 X 坐标（动态计算）
    int m_nBoardStartY;            // 棋盘起点 Y 坐标（动态计算）
    int m_nChessRadius;            // 棋子半径（动态计算）

    // 辅助函数
    void DrawBoard(CDC* pDC);
    void DrawChess(CDC* pDC);


public:
    virtual void OnDraw(CDC* pDC);
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual void OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint);

protected:
    virtual void OnInitialUpdate();
    virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
    virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
    virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);

    // 消息处理函数
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnNewGame();
    afx_msg void OnRollback();
    afx_msg void OnOptions();
    afx_msg void OnSize(UINT nType, int cx, int cy);  
    afx_msg void OnModePvp();
    afx_msg void OnModePvePlayerFirst();
    afx_msg void OnModePveAiFirst();
    afx_msg void OnUpdateModePvp(CCmdUI* pCmdUI);
    afx_msg void OnUpdateModePvePlayerFirst(CCmdUI* pCmdUI);
    afx_msg void OnUpdateModePveAiFirst(CCmdUI* pCmdUI);
    afx_msg LRESULT OnAIMove(WPARAM, LPARAM);
    //afx_msg LRESULT OnAIMove(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG
inline CMyGobangDoc* CMyGobangView::GetDocument() const
{
    return reinterpret_cast<CMyGobangDoc*>(m_pDocument);
}
#endif