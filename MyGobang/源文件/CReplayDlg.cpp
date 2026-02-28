// CReplayDlg.cpp: 实现文件
//

#include "pch.h"
#include "MyGobang.h"
#include "afxdialogex.h"
#include "CReplayDlg.h"
#include "MyGobangDoc.h"


// CReplayDlg 对话框

IMPLEMENT_DYNAMIC(CReplayDlg, CDialogEx)

CReplayDlg::CReplayDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_REPLAY_DIALOG, pParent)
{
    m_pDoc = NULL;
    m_nCurrentStep = 0;
    m_nTotalSteps = 0;
    m_bAutoPlaying = FALSE;
    m_nSelectedIndex = -1;
}

CReplayDlg::~CReplayDlg()
{
}

BOOL CReplayDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 关联控件变量
    m_list.SubclassDlgItem(IDC_REPLAY_LIST, this);
    m_slider.SubclassDlgItem(IDC_REPLAY_SLIDER, this);
    m_staticStep.SubclassDlgItem(IDC_STEP_INFO, this);

    // 设置列表控件样式
    m_list.InsertColumn(0, _T("时间"), LVCFMT_LEFT, 300);
    m_list.InsertColumn(1, _T("结果"), LVCFMT_LEFT, 60);

    // 从文档中获取最近5局记录并显示
    if (m_pDoc)
    {
        int index = 0;
        for (auto it = m_pDoc->m_replayList.begin(); it != m_pDoc->m_replayList.end(); ++it)
        {
            CString strTime = it->time.Format(_T("%Y-%m-%d %H:%M"));
            int nItem = m_list.InsertItem(index, strTime);
            m_list.SetItemText(nItem, 1, it->result);
            index++;
        }
    }

    // 初始化滑块
    m_slider.SetRange(0, 0);
    m_slider.SetPos(0);

    UpdateStepText();

    return TRUE;
}

void CReplayDlg::UpdateStepText()
{
    CString str;
    str.Format(_T("第 %d 步 / 共 %d 步"), m_nCurrentStep, m_nTotalSteps);
    m_staticStep.SetWindowText(str);
}

void CReplayDlg::OnLvnItemchangedReplayList(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if (pNMLV->uChanged & LVIF_STATE && pNMLV->uNewState & LVIS_SELECTED)
    {
        m_nSelectedIndex = pNMLV->iItem;
        if (m_pDoc && m_nSelectedIndex >= 0)
        {
            // 通知文档切换到复盘模式，并加载选中的局
            m_pDoc->SetReplayGame(m_nSelectedIndex);

            // 更新滑块范围和步数
            m_nTotalSteps = (int)m_pDoc->m_replayMoves.size();
            m_slider.SetRange(0, m_nTotalSteps);
            m_slider.SetPos(0);
            m_nCurrentStep = 0;
            UpdateStepText();
        }
    }
    *pResult = 0;
}

void CReplayDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}
void CReplayDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    if (pScrollBar == (CScrollBar*)&m_slider)
    {
        int pos = m_slider.GetPos();
        if (pos != m_nCurrentStep && m_pDoc)
        {
            m_nCurrentStep = pos;
            m_pDoc->ReplayStepTo(m_nCurrentStep);
            UpdateStepText();
        }
    }

    CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CReplayDlg::OnPrevStep()
{
    if (m_nCurrentStep > 0 && m_pDoc)
    {
        m_nCurrentStep--;
        m_slider.SetPos(m_nCurrentStep);
        m_pDoc->ReplayStepTo(m_nCurrentStep);
        UpdateStepText();
    }
}

void CReplayDlg::OnNextStep()
{
    if (m_nCurrentStep < m_nTotalSteps && m_pDoc)
    {
        m_nCurrentStep++;
        m_slider.SetPos(m_nCurrentStep);
        m_pDoc->ReplayStepTo(m_nCurrentStep);
        UpdateStepText();
    }
}

void CReplayDlg::OnAutoPlay()
{
    m_bAutoPlaying = !m_bAutoPlaying;
    if (m_bAutoPlaying)
    {
        SetTimer(1, 1000, NULL); // 每秒一步
        GetDlgItem(IDC_AUTO_PLAY)->SetWindowText(_T("停止"));
    }
    else
    {
        KillTimer(1);
        GetDlgItem(IDC_AUTO_PLAY)->SetWindowText(_T("自动播放"));
    }
}

void CReplayDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == 1)
    {
        OnNextStep();
        if (m_nCurrentStep == m_nTotalSteps)
        {
            // 播放完毕，停止自动播放
            OnAutoPlay();
        }
    }
    CDialogEx::OnTimer(nIDEvent);
}

void CReplayDlg::OnCancel()
{
    if (m_pDoc)
    {
        m_pDoc->m_bReplayMode = false;
        m_pDoc->UpdateAllViews(NULL);
    }
    CDialogEx::OnCancel();
}

BEGIN_MESSAGE_MAP(CReplayDlg, CDialogEx)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_REPLAY_LIST, &CReplayDlg::OnLvnItemchangedReplayList)
    ON_WM_HSCROLL()
    ON_BN_CLICKED(IDC_PREV_STEP, &CReplayDlg::OnPrevStep)
    ON_BN_CLICKED(IDC_NEXT_STEP, &CReplayDlg::OnNextStep)
    ON_BN_CLICKED(IDC_AUTO_PLAY, &CReplayDlg::OnAutoPlay)
    ON_WM_TIMER()
END_MESSAGE_MAP()


// CReplayDlg 消息处理程序
