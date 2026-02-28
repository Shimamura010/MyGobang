#pragma once
class CMyGobangDoc;
#include "afxdialogex.h"


// CReplayDlg 对话框

class CReplayDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CReplayDlg)

public:
	CListCtrl m_list;          // 列表控件
	CSliderCtrl m_slider;      // 滑块控件
	CStatic m_staticStep;      // 步数显示
	CMyGobangDoc* m_pDoc;      // 指向文档的指针
	int m_nCurrentStep;         // 当前步数
	int m_nTotalSteps;          // 总步数
	BOOL m_bAutoPlaying;        // 是否自动播放
	int m_nSelectedIndex;       // 当前选中的局索引
	CReplayDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~CReplayDlg();
	void UpdateStepText();      // 更新步数显示
// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_REPLAY_DIALOG };
#endif

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持
	afx_msg void OnLvnItemchangedReplayList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnPrevStep();
	afx_msg void OnNextStep();
	afx_msg void OnAutoPlay();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	virtual void OnCancel();
	DECLARE_MESSAGE_MAP()
};
