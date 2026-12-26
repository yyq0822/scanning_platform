// PlatformDlg.cpp: 实现文件
//

#include "stdafx.h"
#include "Pulsecheck.h"
//#include "PulsecheckView.h"
#include "PlatformDlg.h"
#include "afxdialogex.h"
#include "netDataAcquisition.h"
// CPlatformDlg 对话框
IMPLEMENT_DYNAMIC(CPlatformDlg, CDialogEx)
CString m_savepath;
CPlatformDlg::CPlatformDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_PLATFORMDLG, pParent)
{
	CString s;
	m_savepath = theApp.GetProfileString(_T("Quick Property Settings"), _T("savepath"), _T("C:\\Temp"));
	m_delaytime = theApp.GetProfileInt(_T("Quick Property Settings"), _T("delaytime") , 1000);
	for (int i = 0; i < 3; i++) {
		s.Format(_T("%d"), i + 1);
		m_mst[i]=0.001*theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformst")+s, 0);
		m_men[i] = 0.001*theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformen") + s, 1000);
		m_mspan[i] = 0.001*theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformspan") + s, 1000);
		//m_stepnum[i] = theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformstepnum") + s, 10);
		m_stepnum[i] = (m_men[i] - m_mst[i]) / m_mspan[i];
		m_mpulse[i] = theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformpulse") + s, 1600);
		m_mspeed[i] = theApp.GetProfileInt(_T("Quick Property Settings"), _T("platformspeed") + s, 10000);
		m_mpos[i] = 0;
	}
	//m_mst[0] = 1.23456;
}

CPlatformDlg::~CPlatformDlg()
{
}

void CPlatformDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO1, m_comb1);
	DDX_Text(pDX, IDC_EDIT1, m_mst[0]);
	DDX_Text(pDX, IDC_EDIT2, m_men[0]);
	DDX_Text(pDX, IDC_EDIT3, m_mspan[0]);
	DDX_Text(pDX, IDC_EDIT4, m_stepnum[0]);
	DDX_Text(pDX, IDC_EDIT5, m_mpulse[0]);
	DDX_Text(pDX, IDC_EDIT6, m_mpos[0]);
	DDX_Text(pDX, IDC_EDIT19, m_mspeed[0]);

	DDX_Text(pDX, IDC_EDIT7, m_mst[1]);
	DDX_Text(pDX, IDC_EDIT8, m_men[1]);
	DDX_Text(pDX, IDC_EDIT9, m_mspan[1]);
	DDX_Text(pDX, IDC_EDIT10, m_stepnum[1]);
	DDX_Text(pDX, IDC_EDIT11, m_mpulse[1]);
	DDX_Text(pDX, IDC_EDIT12, m_mpos[1]);
	DDX_Text(pDX, IDC_EDIT20, m_mspeed[1]);

	DDX_Text(pDX, IDC_EDIT13, m_mst[2]);
	DDX_Text(pDX, IDC_EDIT14, m_men[2]);
	DDX_Text(pDX, IDC_EDIT15, m_mspan[2]);
	DDX_Text(pDX, IDC_EDIT16, m_stepnum[2]);
	DDX_Text(pDX, IDC_EDIT17, m_mpulse[2]);
	DDX_Text(pDX, IDC_EDIT18, m_mpos[2]);
	DDX_Text(pDX, IDC_EDIT21, m_mspeed[2]);
	DDX_Text(pDX, IDC_EDIT22, m_savepath);
	DDX_Text(pDX, IDC_EDIT23, m_delaytime);
}


BEGIN_MESSAGE_MAP(CPlatformDlg, CDialogEx)
	ON_WM_PAINT()
	ON_CBN_SELCHANGE(IDC_COMBO1, &CPlatformDlg::OnCbnSelchangeCombo1)
	ON_BN_CLICKED(IDC_SET, &CPlatformDlg::OnSet)
	ON_BN_CLICKED(IDC_GOX1, &CPlatformDlg::OnGox1)
	ON_BN_CLICKED(IDC_GOX0, &CPlatformDlg::OnGox0)
	ON_BN_CLICKED(IDC_HOMEX, &CPlatformDlg::OnHomex)
	ON_BN_CLICKED(IDC_STOPX, &CPlatformDlg::OnStopx)
	ON_BN_CLICKED(IDC_MOVEX, &CPlatformDlg::OnMovex)

	ON_BN_CLICKED(IDC_GOY1, &CPlatformDlg::OnGoy1)
	ON_BN_CLICKED(IDC_GOY0, &CPlatformDlg::OnGoy0)
	ON_BN_CLICKED(IDC_HOMEY, &CPlatformDlg::OnHomey)
	ON_BN_CLICKED(IDC_STOPY, &CPlatformDlg::OnStopy)
	ON_BN_CLICKED(IDC_MOVEY, &CPlatformDlg::OnMovey)


	ON_BN_CLICKED(IDC_GOZ1, &CPlatformDlg::OnGoz1)
	ON_BN_CLICKED(IDC_GOZ0, &CPlatformDlg::OnGoz0)
	ON_BN_CLICKED(IDC_HOMEZ, &CPlatformDlg::OnHomez)
	ON_BN_CLICKED(IDC_STOPZ, &CPlatformDlg::OnStopz)
	ON_BN_CLICKED(IDC_MOVEZ, &CPlatformDlg::OnMovez)
	ON_BN_CLICKED(IDC_SETPATH, &CPlatformDlg::OnSetpath)
	ON_BN_CLICKED(IDC_STOP3D, &CPlatformDlg::OnStop3d)
	ON_BN_CLICKED(IDC_START3D, &CPlatformDlg::OnStart3d)
END_MESSAGE_MAP()


BOOL  CPlatformDlg::Create()//LPCTSTR lpszTemplateName, CWnd* pParentWnd)
{
	return CDialog::Create(IDD_PLATFORMDLG);
}

void  CPlatformDlg::PostNcDestroy()
{
	delete this;
}

void  CPlatformDlg::OnClose()
{
	ShowWindow(false);
}

// CPlatformDlg 消息处理程序
CString m_scanstr[7] = { _T("XY"),_T("XZ"),_T("YZ") };
BOOL CPlatformDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置此对话框的图标。当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	m_scanmode = 0;
	for (int i = 0; i < 3; i++) {
		m_comb1.InsertString(i, m_scanstr[i]);
	}
	m_comb1.SetCurSel(m_scanmode);
	// TODO: 在此添加额外的初始化代码
	WINDOWPLACEMENT m_winplacement;
	GetDlgItem(IDC_CONNECTDISRECT)->GetWindowPlacement(&m_winplacement);
	m_connectdisrect.top = m_winplacement.rcNormalPosition.top;
	m_connectdisrect.bottom = m_winplacement.rcNormalPosition.bottom;
	m_connectdisrect.left = m_winplacement.rcNormalPosition.left;
	m_connectdisrect.right = m_winplacement.rcNormalPosition.right;
	m_gColor = RGB(0, 255, 128);
	m_rColor = RGB(255, 0, 0);
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CPlatformDlg::Drawconnect() {
	DWORD m_netComstatus0 = GetnetComstatus();
	CDC* pDC = GetDC();
	if (m_netComstatus0 == 0)
	{
		pDC->SelectObject(GetStockObject(LTGRAY_BRUSH));
	}
	else if (m_netComstatus0 == 1)
	{
		pDC->SetDCBrushColor(m_gColor);
		pDC->SelectObject(GetStockObject(DC_BRUSH));
	}
	else if (m_netComstatus0 == 2)
	{
		pDC->SetDCBrushColor(m_rColor);
		pDC->SelectObject(GetStockObject(DC_BRUSH));
	}
	pDC->Ellipse(&m_connectdisrect);
	ReleaseDC(pDC);
}
// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CPlatformDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

void CPlatformDlg::OnCbnSelchangeCombo1()
{
	// TODO: 在此添加控件通知处理程序代码
	int m_sel = m_comb1.GetCurSel();
	if (m_sel < 0)
		m_sel = 0;
	if (m_sel > 2)
		m_sel = 2;
	m_scanmode = m_sel;
}

void CPlatformDlg::OnSet()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	CString s;
	for (int i = 0; i < 3; i++) {
		s.Format(_T("%d"), i + 1);
		theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformst") + s, m_mst[i] * 1000 + 0.0001);
		theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformen") + s, m_men[i] * 1000 + 0.0001);
		theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformspan") + s, m_mspan[i] * 1000 + 0.0001);
		m_stepnum[i] = (m_men[i] - m_mst[i]) / m_mspan[i];
		//theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformstepnum") + s, m_stepnum[i]);
		theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformpulse")+s, m_mpulse[i]);
		if (m_mspeed[i] > 50000) m_mspeed[i] = 50000;
		if (m_mspeed[i] <2500) m_mspeed[i] = 2500;
		theApp.WriteProfileInt(_T("Quick Property Settings"), _T("platformspeed")+s, m_mspeed[i]);
		NetSetSpeed(i, m_mspeed[i]);
	}
	if (m_delaytime < 0) m_delaytime = 0;
	if (m_delaytime > 300000) m_delaytime = 300000;
	theApp.WriteProfileInt(_T("Quick Property Settings"), _T("delaytime"), m_delaytime);
	UpdateData(false);
}
//control
void CPlatformDlg::Backward(int m) {
	NetBackward(m);
}

void CPlatformDlg::Forkward(int m) {
	NetForward(m);
}

void CPlatformDlg::Home(int m) {
	NetBackward(m);
}

void CPlatformDlg::Stop(int m) {
	NetStop(m);
}

void CPlatformDlg::Moveto(int m, double pos) {
	NetMoveto(m, pos*m_mpulse[m]);
}

void CPlatformDlg::OnGox1()
{
	// TODO: 在此添加控件通知处理程序代码
	Forkward(0);
}


void CPlatformDlg::OnGox0()
{
	// TODO: 在此添加控件通知处理程序代码
	Backward(0);
}


void CPlatformDlg::OnHomex()
{
	// TODO: 在此添加控件通知处理程序代码
	Home(0);
}


void CPlatformDlg::OnStopx()
{
	// TODO: 在此添加控件通知处理程序代码
	Stop(0);
}


void CPlatformDlg::OnMovex()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	Moveto(0, m_mpos[0]);
}

void CPlatformDlg::OnGoy1()
{
	// TODO: 在此添加控件通知处理程序代码
	Forkward(1);
}


void CPlatformDlg::OnGoy0()
{
	// TODO: 在此添加控件通知处理程序代码
	Backward(1);
}


void CPlatformDlg::OnHomey()
{
	// TODO: 在此添加控件通知处理程序代码
	Home(1);
}


void CPlatformDlg::OnStopy()
{
	// TODO: 在此添加控件通知处理程序代码
	Stop(1);
}


void CPlatformDlg::OnMovey()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	Moveto(1, m_mpos[1]);
}

void CPlatformDlg::OnGoz1()
{
	// TODO: 在此添加控件通知处理程序代码
	Forkward(2);
}


void CPlatformDlg::OnGoz0()
{
	// TODO: 在此添加控件通知处理程序代码
	Backward(2);
}


void CPlatformDlg::OnHomez()
{
	// TODO: 在此添加控件通知处理程序代码
	Home(2);
}


void CPlatformDlg::OnStopz()
{
	// TODO: 在此添加控件通知处理程序代码
	Stop(2);
}


void CPlatformDlg::OnMovez()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	Moveto(2, m_mpos[2]);
}

void CPlatformDlg::OnSetpath()
{
	// TODO: 在此添加控件通知处理程序代码

	BROWSEINFO bi;
	TCHAR szPath[MAX_PATH];
	bi.hwndOwner = NULL;
	bi.pidlRoot = NULL;
	bi.pszDisplayName = szPath; //此参数如为NULL则不能显示对话框
	bi.lpszTitle = "选择一个目录";
	bi.ulFlags = BIF_RETURNONLYFSDIRS;
	bi.lpfn = NULL;
	bi.iImage = 0;   //初始化入口参数bi结束
	LPITEMIDLIST pIDList = SHBrowseForFolder(&bi);//调用显示选择对话框
	if (pIDList)
	{
		SHGetPathFromIDList(pIDList, szPath);
		//取得文件夹路径到path里
		m_savepath = szPath;//将路径保存在一个CString对象里，m_strPathName为编辑框绑定的一个值类
		theApp.WriteProfileString(_T("Quick Property Settings"), _T("savepath"), m_savepath);
	}
	UpdateData(FALSE);    //将选择的文件夹路径显示在编辑框中
}


void CPlatformDlg::OnStop3d()
{
	// TODO: 在此添加控件通知处理程序代码
}


void CPlatformDlg::OnStart3d()
{
	// TODO: 在此添加控件通知处理程序代码
}
