// CStartDlg.cpp: 实现文件
//

#include "pch.h"
#include "MyGobang.h"
#include "afxdialogex.h"
#include "CStartDlg.h"
#include "CHelpDlg.h"


// CStartDlg 对话框

IMPLEMENT_DYNAMIC(CStartDlg, CDialogEx)

CStartDlg::CStartDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_START_DIALOG, pParent)
{

}

CStartDlg::~CStartDlg()
{
}

void CStartDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CStartDlg, CDialogEx)
	ON_BN_CLICKED(IDC_BTN_START, &CStartDlg::OnBtnStart)
	ON_BN_CLICKED(IDC_BTN_EXIT, &CStartDlg::OnBtnExit)
    ON_BN_CLICKED(IDC_BTN_HELP, &CStartDlg::OnBtnHelp)
END_MESSAGE_MAP()


// CStartDlg 消息处理程序
void CStartDlg::OnBtnStart()
{
	// 关闭启动对话框，返回 IDOK 表示开始游戏
	CDialogEx::OnOK();
}

void CStartDlg::OnBtnExit()
{
	// 退出程序
	CDialogEx::OnCancel();
}

BOOL CStartDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 创建字体：高度40，其他默认
    m_fontTitle.CreatePointFont(400, _T("华文楷体")); // 400 表示 40 磅
    // memset(&lf, 0, sizeof(LOGFONT));
    // lf.lfHeight = 40; // 像素高度
    // _tcscpy_s(lf.lfFaceName, _T("华文楷体"));
    // m_fontTitle.CreateFontIndirect(&lf);

    // 获取标题控件指针
    CWnd* pWnd = GetDlgItem(IDC_STATIC_TITLE); // 确保 ID 正确
    if (pWnd)
    {
        pWnd->SetFont(&m_fontTitle);
    }

    return TRUE; // 返回 TRUE 除非你设置了焦点
}

void CStartDlg::OnBtnHelp()
{
    CHelpDlg dlg;
    dlg.DoModal();
}


