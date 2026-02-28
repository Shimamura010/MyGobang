#pragma once
#include "afxdialogex.h"


// CStartDlg 对话框

class CStartDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CStartDlg)

public:
	afx_msg void OnBtnStart();
	afx_msg void OnBtnExit();
	afx_msg void OnBtnHelp();
	CStartDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~CStartDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_START_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持
	CFont m_fontTitle;   // 标题字体
	virtual BOOL OnInitDialog();

	DECLARE_MESSAGE_MAP()
};
