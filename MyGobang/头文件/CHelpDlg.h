#pragma once
#include "afxdialogex.h"

// CHelpDlg 对话框

class CHelpDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CHelpDlg)

public:
    CHelpDlg(CWnd* pParent = nullptr);
    virtual ~CHelpDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_HELP_DIALOG };
#endif

protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()

private:
    CFont m_fontHelp; // 用于设置字体（可选）
};