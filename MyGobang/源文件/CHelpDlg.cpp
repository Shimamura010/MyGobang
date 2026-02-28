#include "pch.h"
#include "MyGobang.h"
#include "CHelpDlg.h"
#include "afxdialogex.h"

IMPLEMENT_DYNAMIC(CHelpDlg, CDialogEx)

CHelpDlg::CHelpDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_HELP_DIALOG, pParent)
{
}

CHelpDlg::~CHelpDlg()
{
}

void CHelpDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CHelpDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL CHelpDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 设置字体（可选）
    m_fontHelp.CreatePointFont(80, _T("宋体")); 

    CWnd* pText = GetDlgItem(IDC_STATIC);
    if (pText)
    {
        pText->SetFont(&m_fontHelp);

        CString strHelp;
        strHelp = _T("╔════════════════════════════════════╗\n")
            _T("                             五子棋游戏帮助                                                \n")
            _T("╚════════════════════════════════════╝\n\n")

            _T("【文件菜单】\n")
            _T("  ├─ 新建/打开/保存/另存为：管理对局存档\n")
            _T("  └─ 退出：关闭程序\n\n")

            _T("【游戏菜单】\n")
            _T("  ├─ 新游戏：重新开始\n")
            _T("  ├─ 悔棋：退回上一步（仅人人对战）\n")
            _T("  ├─ 切换背景：绿/蓝/黄循环\n")
            _T("  └─  复盘：查看历史对局\n\n")


            _T("【模式菜单】\n")
            _T("  ├─ 人人对战：双人轮流\n")
            _T("  ├─ 人机对战（玩家先手）：玩家执白先走\n")
            _T("  └─ 人机对战（AI先手）：AI执白先走\n\n")

            _T("【游戏规则】\n")
            _T("  • 白棋先行，黑棋后行\n")
            _T("  • 先连成五子者胜\n")
            _T("  • 棋盘满则平局\n\n")

            _T("【操作提示】\n")
            _T("  • 点击棋盘交叉点落子\n")
            _T("  • 右下方状态栏显示当前状态\n")
            _T("  • 复盘时可步进播放\n");

        pText->SetWindowText(strHelp);
    }

    return TRUE;
}