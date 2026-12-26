
// PulsecheckView.cpp : CPulsecheckView 类的实现
//

#include "stdafx.h"
// SHARED_HANDLERS 可以在实现预览、缩略图和搜索筛选器句柄的
// ATL 项目中进行定义，并允许与该项目共享文档代码。
#ifndef SHARED_HANDLERS
#include "Pulsecheck.h"
#endif

#include "PulsecheckDoc.h"
#include "PulsecheckView.h"
#include <math.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif
#include "netDataAcquisition.h"

#include "NetanDlg.h"
CNetanDlg* pNetanWnd = NULL;
#include "PlatformDlg.h"
CPlatformDlg* pPlatformWnd = NULL;

extern CString m_savepath;
double *m_scandata,*m_amplitude,*m_angle;
HWND			MainWndHwnd=NULL;
BOOL m_acquire=false;
int m_filemode = 0;
// CPulsecheckView
IMPLEMENT_DYNCREATE(CPulsecheckView, CFormView)

BEGIN_MESSAGE_MAP(CPulsecheckView, CFormView)
	ON_MESSAGE(WM_DataInBufIrq,OnGetData)
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_BUTTON1, &CPulsecheckView::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_CONNECT, &CPulsecheckView::OnConnect)
	ON_BN_CLICKED(IDC_START, &CPulsecheckView::OnStart)
	ON_BN_CLICKED(IDC_STOP, &CPulsecheckView::OnStop)
	ON_BN_CLICKED(IDC_PREV, &CPulsecheckView::OnPrev)
	ON_BN_CLICKED(IDC_PREV2, &CPulsecheckView::OnPrev2)
	ON_COMMAND(ID_SAVEDATA, &CPulsecheckView::OnSavedata)
	ON_COMMAND(ID_LOADDATA, &CPulsecheckView::OnLoaddata)
	ON_COMMAND(ID_TEST, &CPulsecheckView::OnTest)
	ON_BN_CLICKED(IDC_SAVE, &CPulsecheckView::OnBnClickedSave)
	ON_BN_CLICKED(IDC_LORD, &CPulsecheckView::OnBnClickedLord)
	ON_COMMAND(ID_HELP_NETSET, &CPulsecheckView::OnNetset)
	ON_COMMAND(ID_PLATFORM, &CPulsecheckView::OnPlatform)
	ON_COMMAND(ID_NETAN, &CPulsecheckView::OnNetan)
	ON_BN_CLICKED(IDC_START3D, &CPulsecheckView::OnStart3d)
	ON_BN_CLICKED(IDC_STOP3D, &CPulsecheckView::OnStop3d)
END_MESSAGE_MAP()

// CPulsecheckView 构造/析构
int m_dir;//0 1 2
double m_datagain=1.0;
CPulsecheckView::CPulsecheckView()
	: CFormView(CPulsecheckView::IDD)
{
	// TODO: 在此处添加构造代码
	m_total=32001;
	m_connect=0;
	m_scandata=new double[m_total*2+10];
	m_amplitude = new double[m_total + 10]; 
	m_angle = new double[m_total + 10];
	m_dir=0;
	m_pt=new CPoint[m_total + 10];

	m_curdatanum = 401;
	m_scanmode = 0;
	m_3dscan = 0;
	m_movestep = 0;
}

CPulsecheckView::~CPulsecheckView()
{
}

void CPulsecheckView::DoDataExchange(CDataExchange* pDX)
{
	CFormView::DoDataExchange(pDX);
}

BOOL CPulsecheckView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: 在此处通过修改
	//  CREATESTRUCT cs 来修改窗口类或样式

	return CFormView::PreCreateWindow(cs);
}

int m_netfresh=0;
void CPulsecheckView::ShowMoveCount() {
	CString s, str = _T("  Forwardn  Backwardn  Move\r\n");
	int *d = Getmovecount();// pNetNWnd->m_movecount;
	for (int i = 0; i < 3; i++) {
		s.Format(_T("%c: %d  %d  %d\r\n"), 'X' + i, d[i], d[3 + i], d[6 + i]);
		str += s;
	}
	GetDlgItem(IDC_STATICINFO)->SetWindowText(str);
}
void CPulsecheckView::OnTimer(UINT_PTR nIDEvent)
{
	//
	NetGetStatus();
	m_connect=1;
	if (m_netfresh % 8 == 3) {
		pPlatformWnd->Drawconnect();
		ShowMoveCount();
	}
	CString s, ms;
	DevStatus devstatus = GetDevStatus();
	for (int i = 0; i < 3; i++) {
		int pos = devstatus.axispos[i];// platformpos[i][0];
		s.Format(_T("%6.3f  %d    "), 1.0*pos / pPlatformWnd->m_mpulse[i], pos);//%6.3f %d \r\n%6.3f%
		ms += s;
	}
	pPlatformWnd->GetDlgItem(IDC_STATICPOS)->SetWindowText(ms);
	m_netfresh++;
	#ifdef _DEBUG
	#endif
	if (m_3dscan) {
		HandlezAcquire();
	}
	else if (m_acquire) {
		HandleAcquire();
	}
	CFormView::OnTimer(nIDEvent);
}

void CPulsecheckView::DrawPic(int dm){
	CWnd *pWnd = GetDlgItem(IDC_PIC);
	if(pWnd == NULL)
		return;

	CDC* pDC = pWnd->GetDC();
	if (pDC == NULL)
		return;
	CRect rc;
	pWnd->GetWindowRect(&rc);
	ScreenToClient(&rc);	
	CRect m_nRect(0,0,rc.Width(),rc.Height());

	CBrush m_BkGndBrush;
	m_BkGndBrush.CreateSolidBrush(RGB(54, 192, 64));
	pDC->FillRect(m_nRect, &m_BkGndBrush);

	int color = 255;
	COLORREF m_gridcolor = RGB(color-10, color - 10, color - 10);
	CPen  pen0(PS_SOLID,0,RGB(color, color, color));
	int w=rc.right-rc.left;
	int h=rc.bottom-rc.top;
	int mx = 10;
	CString s;
	for (int i = 1; i < mx; i++) {
		pDC->MoveTo(0, h*i/ mx);
		pDC->LineTo(w, h*i / mx);
	}
	for (int i = 1; i < mx; i++) {
		pDC->MoveTo(w*i/mx, 0);
		pDC->LineTo(w*i / mx, h);
	}
	double m_curmax = 0.00001;
	int m = m_curdatanum / 2-1;
	double  lten = log(10.0);

	double  lten1 = log(100.0);
	for (int i = 0; i < m; i++) {
		if (m_curmax < m_amplitude[i]) {
			m_curmax = m_curmax * 10;
		}
	}
	double tm= log(m_curmax)/lten*10;
	int mk = tm + 0.0001;
	if (tm < 0) mk = tm - 0.0001;
	if(m>0){
		CString s;
		pDC->SetBkMode(TRANSPARENT);
		for (int i = 0; i <= 10; i++) {
			s.Format("%d", mk - i * 10);
			if(i<10)
				pDC->TextOut(5, h*i / 10 +3, s);
			else
				pDC->TextOut(5, h*i / 10 -20, s);
		}
		CPen  pen(PS_SOLID, 0, RGB(192, 32, 162));
		pDC->SelectObject(&pen);

		for (int i = 0; i <=m; i++) {
			if (m_curmax < m_amplitude[i]) {
				m_curmax = m_curmax * 10;
			}
			m_pt[i].x = i * w / m;
			m_pt[i].y = -(log(m_amplitude[i]/m_curmax) / lten) * h/10;
			if (m_pt[i].y < 0) 
				m_pt[i].y = 0;
			if (m_pt[i].y > h) 
				m_pt[i].y = h;
		}
		pDC->Polyline(m_pt,m);
	}
	ReleaseDC(pDC);
}

void CPulsecheckView::DrawTitle(){
	CWnd *pWnd = GetDlgItem(IDC_PIC);
	if(pWnd == NULL)
		return;
	CRect rc;
	double m_r=mratio;
	pWnd->GetWindowRect(&rc);
	{
		CDC* pDC=GetDlgItem(IDC_PIC)->GetDC();
		pDC->SetBkMode (TRANSPARENT);
		CString s;
		CFont myFont2;
		myFont2.CreateFont(18*m_r, 0, 0, 0, 100, 0, 0, 0,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, _T ("Arial BOLD"));
		pDC->SelectObject(&myFont2);

		int w=rc.right-rc.left;
		int h=rc.bottom-rc.top;
		for(int i=0;i<=10;i++){
			pDC->MoveTo(5,(h-1)*i/10);
			pDC->LineTo(0,(h-1)*i/10);
			s.Format(_T("%2.1f"),(10-i)*0.1);
		}
		double st=-10.0,en=-st;
		
		for(int i=0;i<=10;i++){
			pDC->MoveTo((w-1)*i/10,h-6);
			pDC->LineTo((w-1)*i/10,h-1);
			s.Format(_T("%4.3f"),st+(en-st)*i/10);
			pDC->TextOut((w-1)*i/10-12*m_r,h+5 * m_r,s);
		}
		//
		CFont myFont1;
		myFont1.CreateFont(20*m_r, 0, 900, 0, 100, 0, 0, 0,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, _T ("Arial BOLD"));
		pDC->SelectObject(&myFont1);
		if(mratio>1.4)
			pDC->TextOut(-36*mratio, h/2+55, _T("Intensity(db)"));
		else
			pDC->TextOut(-40*mratio, h/2+55, _T("Intensity(db)"));
		ReleaseDC(pDC);
		return;
	}
}

void CPulsecheckView::OnDraw(CDC* pDC) //xpsan 140 224 
{
	int color = 220;
	COLORREF m_backcolor=RGB(color, color, color);
	CRect rect;
	GetClientRect(&rect);
	CBrush tempbrush(m_backcolor);
	pDC->FillRect(rect,&tempbrush);
	DrawTitle();
	DrawPic();	
}

CFont myFont2;
void CPulsecheckView::AdjustPos(){
	WINDOWPLACEMENT		m_winplacement;
	int width=::GetSystemMetrics(SM_CXSCREEN);
	int height=::GetSystemMetrics(SM_CYSCREEN);
	mratio=width*1.0/1400;
	if(mratio<1.0) mratio=1.0;
	if(mratio>2.5) mratio= 2.5;
	//mratio=1.75;
	int nh=155 * mratio;
	int rspan = 420;

	m_winplacement.rcNormalPosition.top = 54 * mratio;
	m_winplacement.rcNormalPosition.left = 60 * mratio;
	m_winplacement.rcNormalPosition.bottom = height-nh-50 * mratio;
	m_winplacement.rcNormalPosition.right = width- rspan * mratio;
	m_winplacement.showCmd = SW_SHOW;
	GetDlgItem(IDC_PIC)->SetWindowPlacement(&m_winplacement);

	m_winplacement.rcNormalPosition.top = height-nh;
	m_winplacement.rcNormalPosition.left = 80*mratio;
	m_winplacement.rcNormalPosition.bottom = height-nh+25*mratio;
	m_winplacement.rcNormalPosition.right = 160*mratio;
	m_winplacement.showCmd = SW_SHOW;

	m_winplacement.rcNormalPosition.top = height-nh;
	m_winplacement.rcNormalPosition.left = 180*mratio;
	m_winplacement.rcNormalPosition.bottom = height-nh+95*mratio;
	m_winplacement.rcNormalPosition.right = 260*mratio;
	
	//xu ceyear
	int lpos= width - (rspan-40) * mratio,rpos= width  - 20 * mratio;
	m_winplacement.rcNormalPosition.top = 20 * mratio;
	m_winplacement.rcNormalPosition.left = lpos;
	m_winplacement.rcNormalPosition.bottom = height*2/5 - 40 * mratio;
	m_winplacement.rcNormalPosition.right = rpos;
	GetDlgItem(IDC_GROUP)->SetWindowPlacement(&m_winplacement);
	for (int i = 0; i < 4; i++) {
		m_winplacement.rcNormalPosition.top = 30 * mratio+25 * mratio+(i*40)* mratio;
		m_winplacement.rcNormalPosition.left = lpos+80* mratio;
		m_winplacement.rcNormalPosition.bottom = 30 * mratio + 25 * mratio + (i * 40+26)* mratio;;
		m_winplacement.rcNormalPosition.right = lpos + 220 * mratio;;
		if (i == 0) GetDlgItem(IDC_PREV2)->SetWindowPlacement(&m_winplacement);
		if (i == 1) GetDlgItem(IDC_PREV)->SetWindowPlacement(&m_winplacement);
		if (i == 2) {
			m_winplacement.rcNormalPosition.left = lpos + 40 * mratio;
			m_winplacement.rcNormalPosition.right = lpos + 300 * mratio;;
			m_winplacement.rcNormalPosition.bottom = 55 * mratio + 25 * mratio + (i * 40 + 86)* mratio;;
			GetDlgItem(IDC_STATICINFO)->SetWindowPlacement(&m_winplacement);
		}
	}
	//plafform
	int platpos = height * 2 / 5 + 20 * mratio;
	m_winplacement.rcNormalPosition.top = platpos;
	m_winplacement.rcNormalPosition.left = lpos;
	m_winplacement.rcNormalPosition.bottom = height - 100 * mratio;
	m_winplacement.rcNormalPosition.right = rpos;
	GetDlgItem(IDC_GROUP1)->SetWindowPlacement(&m_winplacement);
	for (int i = 0; i < 2; i++) {
		m_winplacement.rcNormalPosition.top = platpos + 25 * mratio ;
		m_winplacement.rcNormalPosition.left = lpos + 40 * mratio + 130 * i * mratio;
		m_winplacement.rcNormalPosition.bottom = platpos + 25 * mratio  +26* mratio;;
		m_winplacement.rcNormalPosition.right = lpos + 140 * mratio + 130 * i * mratio;
	}
	platpos -= 20 * mratio;
	for(int i=1;i<6;i++){
		m_winplacement.rcNormalPosition.top = platpos + 25 * mratio + (i * 40)* mratio;
		m_winplacement.rcNormalPosition.left = lpos + 40 * mratio ;
		m_winplacement.rcNormalPosition.bottom = platpos + 25 * mratio + +(i * 40 + 26)* mratio;;
		m_winplacement.rcNormalPosition.right = lpos + 140 * mratio;
		if (i == 1) {
			GetDlgItem(IDC_START)->SetWindowPlacement(&m_winplacement);
			m_winplacement.rcNormalPosition.left = lpos + 180 * mratio;
			m_winplacement.rcNormalPosition.right = lpos + 280 * mratio;
			GetDlgItem(IDC_START3D)->SetWindowPlacement(&m_winplacement);
		}
		if (i == 2) {
			GetDlgItem(IDC_STOP)->SetWindowPlacement(&m_winplacement);
			m_winplacement.rcNormalPosition.left = lpos + 180 * mratio;
			m_winplacement.rcNormalPosition.right = lpos + 280 * mratio;
			GetDlgItem(IDC_STOP3D)->SetWindowPlacement(&m_winplacement);
		}
		if (i == 3) GetDlgItem(IDC_BUTTON1)->SetWindowPlacement(&m_winplacement);
		if (i == 4) {
			m_winplacement.rcNormalPosition.left = lpos + 60 * mratio;
			m_winplacement.rcNormalPosition.right = lpos + 300 * mratio;
			m_winplacement.rcNormalPosition.bottom = platpos + 65 * mratio + (i * 40 + 86)* mratio;;
			GetDlgItem(IDC_STATIC11)->SetWindowPlacement(&m_winplacement);
		}
	}	
	
	myFont2.CreateFont(18*mratio, 0, 0, 0, 0, 0, 0, 0,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH, _T ("Arial"));
	//
	GetDlgItem(IDC_CONNECT)->SetFont(&myFont2);
	GetDlgItem(IDC_START)->SetFont(&myFont2);
	GetDlgItem(IDC_STOP)->SetFont(&myFont2);
	GetDlgItem(IDC_START3D)->SetFont(&myFont2);
	GetDlgItem(IDC_STOP3D)->SetFont(&myFont2);
	//
	GetDlgItem(IDC_STATIC1)->SetFont(&myFont2);
	GetDlgItem(IDC_PREV2)->SetFont(&myFont2);
	GetDlgItem(IDC_PREV)->SetFont(&myFont2);
	GetDlgItem(IDC_STATIC11)->SetFont(&myFont2);
	GetDlgItem(IDC_BUTTON1)->SetFont(&myFont2);
	GetDlgItem(IDC_NEXT2)->SetFont(&myFont2);
	GetDlgItem(IDC_NEXT)->SetFont(&myFont2);
}

#include <MMSystem.h>
#pragma comment(lib,"winmm.lib")
LARGE_INTEGER nEndTime, nBeginTime, nFreq;
void CALLBACK CallBackFunc(UINT uTimerID, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2)
{
	NetRevUDPPacket();
}

void CPulsecheckView::OnInitialUpdate()
{
	CFormView::OnInitialUpdate();
	AdjustPos();

	MainWndHwnd=this->m_hWnd; 
	InitNetNWnd();

	if (pNetanWnd == NULL) {//* 
		pNetanWnd = new CNetanDlg;
		if (pNetanWnd->Create()) {
			pNetanWnd->ShowWindow(false);
		}
	}

	if (pPlatformWnd == NULL) {//* 
		pPlatformWnd = new CPlatformDlg;
		if (pPlatformWnd->Create()) {
			pPlatformWnd->ShowWindow(false);
		}
	}

	SetTimer(101,100,NULL);
	// 添加工具提示
	QueryPerformanceFrequency(&nFreq);
	QueryPerformanceCounter(&nBeginTime);//获取开始时刻计数值
	timeSetEvent(1, 1, CallBackFunc, (DWORD)NULL, TIME_PERIODIC);

}

LRESULT CPulsecheckView::OnGetData(WPARAM wParam,LPARAM lParam)
{
	ULONG	buffIndex;
	int		i,temInt;
	//
	buffIndex = (ULONG)wParam;
	int scannum=(ULONG)lParam;
	return 1;
}
// CPulsecheckView 诊断

#ifdef _DEBUG
void CPulsecheckView::AssertValid() const
{
	CFormView::AssertValid();
}

void CPulsecheckView::Dump(CDumpContext& dc) const
{
	CFormView::Dump(dc);
}

CPulsecheckDoc* CPulsecheckView::GetDocument() const // 非调试版本是内联的
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CPulsecheckDoc)));
	return (CPulsecheckDoc*)m_pDocument;
}
#endif //_DEBUG


// CPulsecheckView 消息处理程序

void CPulsecheckView::OnBnClickedButton1()
{
	// TODO: 在此添加控件通知处理程序代码
	pPlatformWnd->ShowWindow(true);
}

void CPulsecheckView::OnConnect()
{
	// TODO: 在此添加控件通知处理程序代码
}
//control
int CPulsecheckView::IsAxisMove() {
	DevStatus devstatus= GetDevStatus();
	for (int i = 0; i < 3; i++) {
		if (devstatus.m_status[i]) return 1;
	}
	return 0;
}

void CPulsecheckView::GetTargetpos(int step) {
	CString s,s1;
	int p = step % (m_xnum + 1),q= step / (m_xnum + 1);
	if(m_3dscan) s1.Format("%d_", m_curzstep+1);
	if(q%2==1){
		s.Format("%d_%d.txt",q+1, m_xnum - p+1);
		m_targetpos[0] = m_pst[0] + m_xspan * (m_xnum-p);
	}
	else{
		s.Format("%d_%d.txt", q + 1, p + 1);
		m_targetpos[0] = m_pst[0]+ m_xspan*p;
	}
	m_targetpos[1] = m_pst[1] + m_yspan*q;
	m_curname= s1+s;
}

void CPulsecheckView::HandleAcquire() {
	int m = m_curaxis[0], n = m_curaxis[1];
	m_xst++;
	if (IsAxisMove() == 0 && m_xst >5) {
		if (m_movestep == 0) {
			m_movestep = 1;
			m_movestart = GetTickCount();
		}
		if (m_movestep == 1) {
			DWORD m_end = GetTickCount();
			int  t = m_end - m_movestart;
			if (t >= pPlatformWnd->m_delaytime){
				pNetanWnd->Readdata(1);
				m_curstep++;	
				{
					CString s;
					s.Format("\r\n扫描中,共%d组\r\n当前第%d组\r\n %4.2f",  m_totalstep, m_curstep, 100.0*m_curstep / m_totalstep);
					SetScaninfo(s+ "%");
				}
				Getcedata((char *)pNetanWnd->rd_Buf_Data, pNetanWnd->m_retCnt);
				CString PathName= Acqroute+"\\data\\"+ m_curname;
				pNetanWnd->Savedata(PathName);

				PathName = Acqroute + "\\amp_phase\\" + m_curname;
				Saveamp(PathName);

				DrawPic();
				GetTargetpos(m_curstep);
				if (m_curstep < m_totalstep)
					MoveStep();
				m_oldtargetpos[0] = m_targetpos[0];
				m_oldtargetpos[1] = m_targetpos[1];
				if (m_curstep >= m_totalstep) {
					SetScaninfo("平台成像结束");
					m_acquire = false;
				}
				m_movestep = 0;
				m_xst = 0;
			}
		}
	}
}

void CPulsecheckView::MoveStep(){
	int n = 1;
	int m =  m_curaxis[n];
	//y
	int span = m_targetpos[n] - m_oldtargetpos[n];
	if (span>0) {
		NetForwardn(m, span);

		Sleep(10);
	}
	else if(span<0) {
		NetBackwardn(m, -span);
		Sleep(10);
	}

	//x
	n = 0;
	m = m_curaxis[n];
	span = m_targetpos[n] - m_oldtargetpos[n];
	if (span > 0) {
		NetForwardn(m, span);
	}
	else if (span < 0) {
		NetBackwardn(m, -span);
	}
}

void CPulsecheckView::SetScaninfo(CString info) {
	GetDlgItem(IDC_STATIC11)->SetWindowText(info);
}

void CPulsecheckView::SetSavePath() {
	CString  strFindFile = m_savepath;
	CFileFind  ff;
	BOOL  bWorking;// = ff.FindFile(strFindFile);
	CTime time = CTime::GetCurrentTime();
	int time1 = time.GetYear() * 10000 + time.GetMonth() * 100 + time.GetDay();

	CString str; str.Format("\\%d", time1);
	Dataroute=strFindFile+str;
	bWorking  =  ff.FindFile(Dataroute);
	if(!bWorking) 
		CreateDirectory(Dataroute,NULL);

	time1 = time.GetHour() * 10000 + time.GetMinute() * 100 + time.GetSecond()+1000000;
	str.Format("%d", time1);
	str = str.Right(6);
	str = "\\" + str;
	Acqroute = Dataroute + str;//Dataroute
	bWorking = ff.FindFile(Acqroute);
	if (!bWorking)
		CreateDirectory(Acqroute, NULL);
	CString mdir= Acqroute + "\\data";
	bWorking = ff.FindFile(mdir);
	if (!bWorking)
		CreateDirectory(mdir, NULL);
	mdir = Acqroute + "\\amp_phase";
	bWorking = ff.FindFile(mdir);
	if (!bWorking)
		CreateDirectory(mdir, NULL);
}

void CPulsecheckView::SaveScaninfo() {
	CStdioFile tgtfile;
	if (tgtfile.Open(Acqroute+"\\info.txt", CFile::modeCreate | CFile::modeWrite | CFile::typeText) == FALSE) {
		return;
	}
	CString str1;
	tgtfile.WriteString("采集信息\n");
	if (m_3dscan) {
		tgtfile.WriteString("采集模式:3维扫描\n");
		CString m_mode1 = "XYZ";
		for(int i=0;i<3;i++){
			int m_num = pPlatformWnd->m_stepnum[i];
			str1.Format("轴%c信息:起始位置%6.2f  结束位置%6.2f    步长%6.3f     步数 %d\n", m_mode1.GetAt(i),
				pPlatformWnd->m_mst[i], pPlatformWnd->m_men[i], pPlatformWnd->m_mspan[i], m_num);
			tgtfile.WriteString(str1);		
		}
	}
	else{
		CString m_mode[3] = {"XY","XZ" ,"YZ" };
		str1.Format("采集模式:%s\n", m_mode[m_scanmode]);
		tgtfile.WriteString(str1);

		CString m_mode1 = "XYZ" ;
		int m = m_curaxis[0], n = m_curaxis[1];
		str1.Format("轴%c信息:起始位置%6.2f  结束位置%6.2f    步长%6.3f     步数 %d\n", m_mode1.GetAt(m),
			pPlatformWnd->m_mst[m], pPlatformWnd->m_men[m], pPlatformWnd->m_mspan[m], m_xnum);
		tgtfile.WriteString(str1);
		str1.Format("轴%c信息:起始位置%6.2f  结束位置%6.2f    步长%6.3f     步数 %d\n", m_mode1.GetAt(n),
			pPlatformWnd->m_mst[n], pPlatformWnd->m_men[n], pPlatformWnd->m_mspan[n], m_ynum);
		tgtfile.WriteString(str1);
	}
	tgtfile.Close();
}

void CPulsecheckView::OnStart()
{
	// TODO: 在此添加控件通知处理程序代码
	//if(m_connect==0) return;
	if (IsAxisMove()) {
		AfxMessageBox(_T("还有轴在移动中"));
		return;
	}
	m_xst = m_yst = 0;
	if (m_3dscan) 
		m_scanmode = 0;
	else{
		m_scanmode = pPlatformWnd->m_scanmode;
		NetInitCount();
	}
	m_curaxis[0] = 0;//横向轴
	m_curaxis[1] = 1;//y
	if (m_scanmode == 1) {
		m_curaxis[1] = 2;
	}
	if (m_scanmode == 2) {
		m_curaxis[0] = 1;//横向轴
		m_curaxis[1] = 2;
	}
	int m = m_curaxis[0], n = m_curaxis[1];
	m_xnum = pPlatformWnd->m_stepnum[m];
	m_ynum = pPlatformWnd->m_stepnum[n];
	if (m_xnum < 0 || m_ynum < 0) return;
	m_curstep = 0;
	m_totalstep = (m_xnum + 1)*(m_ynum + 1);
	DevStatus devstatus = GetDevStatus();
	m_oldtargetpos[0] = devstatus.axispos[m];
	m_oldtargetpos[1] = devstatus.axispos[n];
	m_mpulse[0] = pPlatformWnd->m_mpulse[m];
	m_mpulse[1] = pPlatformWnd->m_mpulse[n];
	m_xspan = pPlatformWnd->m_mspan[m] * m_mpulse[0];
	m_yspan = pPlatformWnd->m_mspan[n] * m_mpulse[1]; 
	m_pst[0]= pPlatformWnd->m_mst[m] * m_mpulse[0];
	m_pst[1] = pPlatformWnd->m_mst[n] * m_mpulse[1];
	GetTargetpos(m_curstep);
	MoveStep();
	m_oldtargetpos[0] = m_targetpos[0];
	m_oldtargetpos[1] = m_targetpos[1];
	m_acquire = true;
	m_movestep = 0;
	if(m_3dscan==0){
		SetSavePath();
		SaveScaninfo();
		SetScaninfo("平台成像中");
	}
}

void CPulsecheckView::OnStop()
{
	// TODO: 在此添加控件通知处理程序代码
	if (m_3dscan) {
		AfxMessageBox(_T("3D平台成像没有结束"));
		return;
	}
	SetScaninfo("平台成像结束");
	m_acquire =false;
}

//3d scan
void CPulsecheckView::GetTargetzpos(int step) {
	m_targetpos[2] = m_pst[2] + m_zspan * step;
}

void CPulsecheckView::MovezStep() {
	int n = 2;	
	//z
	int span = m_targetpos[n] - m_oldtargetpos[n];
	if (span > 0) {
		NetForwardn(2, span);
		Sleep(10);
	}
	else if (span < 0) {
		NetBackwardn(2, -span);
		Sleep(10);
	}
}

void CPulsecheckView::HandlezAcquire() {
	int m = m_curaxis[0], n = m_curaxis[1];
	m_xst++;
	if (IsAxisMove() == 0 && m_xst > 5) {
		if (m_acquire == false) {
			OnStart();
		}
		else{
			if (m_movestep == 0) {
				m_movestep = 1;
				m_movestart = GetTickCount();
			}
			if (m_movestep == 1) {
				DWORD m_end = GetTickCount();
				int  t = m_end - m_movestart;
				if (t >= pPlatformWnd->m_delaytime) {
					pNetanWnd->Readdata(1);
					m_curstep++;
					{
						CString s, s1;
						s1.Format("\r\n扫描中,Z轴共%d组 当前第%d组", m_totalzstep, m_curzstep + 1);
						s.Format("\r\n  XY扫描,共%d组\r\n当前第%d组\r\n %4.2f", m_totalstep, m_curstep, 100.0*m_curstep / m_totalstep);
						SetScaninfo(s1 + s + "%");
					}
					Getcedata((char *)pNetanWnd->rd_Buf_Data, pNetanWnd->m_retCnt);
					CString PathName = Acqroute + "\\data\\" + m_curname;
					pNetanWnd->Savedata(PathName);
					PathName = Acqroute + "\\amp_phase\\" + m_curname;
					Saveamp(PathName);

					DrawPic();
					GetTargetpos(m_curstep);
					if (m_curstep < m_totalstep)
						MoveStep();
					m_oldtargetpos[0] = m_targetpos[0];
					m_oldtargetpos[1] = m_targetpos[1];
					if (m_curstep >= m_totalstep) {
						//SetScaninfo("平台成像结束");
						m_acquire = false;
						m_curzstep++;
						GetTargetzpos(m_curzstep);
						if (m_curzstep < m_totalzstep)
							MovezStep();
						else
							m_3dscan = 0;
						m_oldtargetpos[2] = m_targetpos[2];
					}
					m_movestep = 0;
					m_xst = 0;
				}
			}
		}
	}
}

void CPulsecheckView::Start3dscan()
{
	// TODO: 在此添加控件通知处理程序代码
	if (IsAxisMove()) {
		AfxMessageBox(_T("还有轴在移动中"));
		return;
	}
	if (m_3dscan) {
		AfxMessageBox(_T("上次3D平台成像没有结束"));
		return;
	}
	if (m_acquire) {
		AfxMessageBox(_T("上次平台成像没有结束"));
		return;
	}
	m_xst = 0;
	int m = 2;
	m_znum = pPlatformWnd->m_stepnum[m];
	if (m_znum < 0 ) return;
	NetInitCount();
	m_curzstep = 0;
	m_totalzstep = m_znum + 1;
	DevStatus devstatus = GetDevStatus();
	m_oldtargetpos[2] = devstatus.axispos[m];
	m_mpulse[2] = pPlatformWnd->m_mpulse[m];
	m_zspan = pPlatformWnd->m_mspan[m] * m_mpulse[2];
	m_pst[2] = pPlatformWnd->m_mst[m] * m_mpulse[2];
	GetTargetzpos(m_curzstep);
	MovezStep();
	m_oldtargetpos[2] = m_targetpos[2];
	//m_oldtargetpos[0] = m_targetpos[0];
	//m_oldtargetpos[1] = m_targetpos[1];
	m_3dscan = 1;
	SetSavePath();
	SaveScaninfo();
	SetScaninfo("3D平台成像中");
}

void CPulsecheckView::Stop3dscan()
{
	// TODO: 在此添加控件通知处理程序代码
	m_3dscan = 0;
	m_acquire = false;
	SetScaninfo("3D成像结束");
}

void CPulsecheckView::OnPrev()
{
	// TODO: 在此添加控件通知处理程序代码
	pNetanWnd->ShowWindow(true);
}

void CPulsecheckView::OnPrev2()
{
	// TODO: 在此添加控件通知处理程序代码
	pNetanWnd->Readdata(0);
}

void CPulsecheckView::OnSavedata()
{
	// TODO: 在此添加命令处理程序代码
}

void CPulsecheckView::Saveamp(CString PathName) {

	CStdioFile tgtfile;
	if (tgtfile.Open(PathName, CFile::modeCreate | CFile::modeWrite | CFile::typeText) == FALSE) {
		return;
	}
	CString str1;
	//int m_scannum = m_curdatanum / 2;
	for (int i = 0; i < m_curdatanum / 2; i++) {
		str1.Format("%.11f,%5.3f\n", m_amplitude[i], m_angle[i]);
		tgtfile.WriteString(str1);
	}
	tgtfile.Close();
}

void CPulsecheckView::Getcedata(char *d, int len) {
	int k = len / 20;
	double a;
	int m = 0;
	char md[32];
	md[19] = 0;
	for (int i = 0; i < k; i++) {
		int p = i * 20;
		//d[p] = 0;
		for (int j = 0; j < 19; j++) md[j] = d[j + p];
		int n = sscanf(md, "%lf ", &a);
		if (n == 1)
			m_scandata[m++] = a;
	}
	m_curdatanum = m;
	for (int i = 0; i < m / 2; i++) {
		double x = m_scandata[i * 2];
		double y = m_scandata[i * 2 + 1];
		m_amplitude[i] = x*x + y * y;
		double m_amp = sqrt(x*x + y * y);
		double angle = acos(x / m_amp);
		if (y < 0)
			angle = -angle;//PI*2;
		m_angle[i] = angle;
	}
}

void CPulsecheckView::Readdata(CString PathName){
	CFile tgtfile;
	if(tgtfile.Open(PathName,CFile::modeRead)==FALSE){
			return ;
	}
	int len = tgtfile.GetLength();
	char *d = new char[len + 20];
	tgtfile.Read(d, len);
	Getcedata(d, len);
	tgtfile.Close();
	delete[] d;
	DrawPic();
}

void CPulsecheckView::OnLoaddata()
{
	// TODO: 在此添加命令处理程序代码
	m_filemode = 1;
	static char BASED_CODE  szFilter[]= "TXT File(*.txt)|*.txt|";

	CString PathName;
	//PathName = PathName +"\\bmp\\1.bmp";
	CFileDialog FileDlg( TRUE, NULL, NULL, OFN_HIDEREADONLY| OFN_OVERWRITEPROMPT, szFilter,this );

	if( FileDlg.DoModal() == IDOK ){
		PathName = FileDlg.GetPathName();		
		Readdata(PathName);
	}
	else
		;//return
	m_filemode = 0;
}

void CPulsecheckView::OnTest()
{
	// TODO: 在此添加命令处理程序代码
	if(m_connect==0) return;
	ShowNetNWnd();
}

void CPulsecheckView::OnBnClickedSave()
{
	// TODO: 在此添加控件通知处理程序代码
	OnSavedata();
}

void CPulsecheckView::OnBnClickedLord()
{
	// TODO: 在此添加控件通知处理程序代码
	OnLoaddata();
}

void CPulsecheckView::OnNetset()
{
	// TODO: 在此添加命令处理程序代码
	ShowNetsel();
}

void CPulsecheckView::OnPlatform()
{
	// TODO: 在此添加命令处理程序代码
	pPlatformWnd->ShowWindow(true);
}

void CPulsecheckView::OnNetan()
{
	// TODO: 在此添加命令处理程序代码
	pNetanWnd->ShowWindow(true);
}

void CPulsecheckView::OnStart3d()
{
	// TODO: 在此添加控件通知处理程序代码
	Start3dscan();
}

void CPulsecheckView::OnStop3d()
{
	// TODO: 在此添加控件通知处理程序代码
	Stop3dscan();
}
