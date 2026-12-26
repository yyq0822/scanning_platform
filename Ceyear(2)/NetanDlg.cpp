
// visatestDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "Pulsecheck.h"
#include "NetanDlg.h"
#include "afxdialogex.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

ViSession analyzer;
//仪器句柄
ViSession defaultRM; //通道
//超时时间
char buff[256];
const char analyzerString[VI_FIND_BUFLEN] = "TCPIP0::192.168.1.20::5025::SOCKET";
//指令存储字符串
ViStatus status;
int m_connect = 0;
CString ms;

// CNetanDlg 对话框
CNetanDlg::CNetanDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CNetanDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_autoconnect = 0;

	m_power = -5;
	m_stpulse = 10;
	m_enpulse = 43;
	m_setstpulse = m_stpulse; m_setenpulse = m_enpulse;
	m_address = analyzerString;
	m_devices21 = "CH1_WIN1_LINE1_PARAM1_S21";
	m_retCnt = 0;
	rd_Buf_Data = new ViByte[1000000];
}

CNetanDlg::~CNetanDlg()
{
}

void CNetanDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Check(pDX, IDC_CHECK1, m_autoconnect);
	DDX_Control(pDX, IDC_COMBO1, m_comb1);
	DDX_Control(pDX, IDC_COMBO2, m_comb2);
	DDX_Text(pDX, IDC_EDIT2, m_power);
	DDX_Text(pDX, IDC_EDIT3, m_stpulse);
	DDX_Text(pDX, IDC_EDIT4, m_enpulse);
	DDX_Text(pDX, IDC_EDIT5, m_address);
	DDX_Text(pDX, IDC_EDIT6, m_devices21);
}

BEGIN_MESSAGE_MAP(CNetanDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON1, &CNetanDlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CNetanDlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_READDATA, &CNetanDlg::OnReaddata)
	ON_BN_CLICKED(IDC_SET, &CNetanDlg::OnSet)
	ON_CBN_SELCHANGE(IDC_COMBO1, &CNetanDlg::OnCbnSelchangeCombo1)
	ON_BN_CLICKED(IDC_SETPOWER, &CNetanDlg::OnSetpower)
	ON_BN_CLICKED(IDC_SETLEN, &CNetanDlg::OnSetlen)
	ON_BN_CLICKED(IDC_CMEASURE, &CNetanDlg::OnCmeasure)
	ON_CBN_SELCHANGE(IDC_COMBO2, &CNetanDlg::OnCbnSelchangeCombo2)
	ON_BN_CLICKED(IDC_BUTTON6, &CNetanDlg::OnBnClickedButton6)
END_MESSAGE_MAP()


BOOL  CNetanDlg::Create()//LPCTSTR lpszTemplateName, CWnd* pParentWnd)
{
	return CDialog::Create(IDD_NETANDLG);
}

void  CNetanDlg::PostNcDestroy()
{
	delete this;
}

void  CNetanDlg::OnClose()
{
	ShowWindow(false);
}
// CNetanDlg 消息处理程序
int m_cedatanum[20] = {0,1,2,3,11,21,51,101,201,401,801,1601,3201,6401,12801,16001,20001,32001};
CString m_formatstr[] = {"MLINear","MLOGarithmic", "PHASe","IMAGinary","REAL","POLar","SMITh","SWR","GDELay", "UPHase","PPHase","MIMPedance" };
CString m_formatdis[] = { "线性幅度","对数幅度", "相位","虚部","实部","极坐标","史密斯圆图","驻波比","群延迟", "展开相位","正相位","阻抗" };
BOOL CNetanDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置此对话框的图标。当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	m_numsel = 0;
	for (int i = 0; i < 18; i++) {
		if (i == 0) {
			m_comb1.InsertString(i, _T("自定义"));
		}
		else{
			CString ms;
			ms.Format(_T("%d"), m_cedatanum[i]);
			m_comb1.InsertString(i, ms);
		}
	}
	m_comb1.SetCurSel(m_numsel);

	m_formatsel = 0;
	for (int i = 0; i < 12; i++) {
		m_comb2.InsertString(i, m_formatdis[i]);
	}
	m_comb2.SetCurSel(m_formatsel);

	GetDlgItem(IDC_EDIT7)->SetWindowText("CH1_WIN1_LINE1_PARAM1_S21");
	GetDlgItem(IDC_EDIT8)->SetWindowText("S21");//A/R1
	GetDlgItem(IDC_EDIT9)->SetWindowText("2");
	GetDlgItem(IDC_EDIT12)->SetWindowText("CALCulate:DATA? SDATA");
	GetDlgItem(IDC_EDIT10)->SetWindowText("1001");
	// TODO: 在此添加额外的初始化代码
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CNetanDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
		CDialogEx::OnSysCommand(nID, lParam);
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CNetanDlg::OnPaint()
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

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CNetanDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CNetanDlg::OnBnClickedButton1()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	status = viOpenDefaultRM(&defaultRM);
	status = viOpen(defaultRM, (ViRsrc)m_address.GetBuffer(), VI_NULL, VI_NULL,
	&analyzer);//analyzerString
	if(status<VI_SUCCESS)
	{
	//连接失败，执行退出操作
		GetDlgItem(IDC_STATIC1)->SetWindowText("Connect error");
	}
	else
	{ //如果是采用LAN-SOCKET方式控制，则需设置终止符属性
	status = viSetAttribute (analyzer, VI_ATTR_TERMCHAR, '\n');
	status = viSetAttribute (analyzer ,VI_ATTR_TERMCHAR_EN,VI_TRUE);
	status = viSetAttribute(analyzer, VI_ATTR_TMO_VALUE, 5000);
		GetDlgItem(IDC_STATIC1)->SetWindowText("Connect success");
		m_connect = 1;
	}
	m_address.ReleaseBuffer();
}

void CNetanDlg::OnBnClickedButton2()
{
	// TODO: 在此添加控件通知处理程序代码
	CString s;
	ViUInt32 retCnt;
	sprintf(buff, "*CLS\n");//复位状态寄存器
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	if(status< VI_SUCCESS)
		s.Format("*CLS  error\n");
	else
		s.Format("*CLS  %d\n", retCnt);
	ms = s;
	sprintf(buff, " *RST\n");//复位仪器
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	if (status < VI_SUCCESS)
		s.Format("*RST  error\n");
	else
		s.Format("*RST  %d\n", retCnt);
	ms+= s;
	GetDlgItem(IDC_STATIC2)->SetWindowText(ms);
}

void CNetanDlg::Readdata(int readtype) {
	ViStatus status;
	ViUInt32 retCnt = 0;
	int points = 0;
	//选择测量
	CString m_s21;
	m_s21.Format(":CALCulate:PARameter:SELect '	%s'\n", m_devices21.GetBuffer());
	status = viPrintf(analyzer, m_s21.GetBuffer());//CH1_WIN1_LINE1_PARAM1,S21,CH1_WIN1_LINE1,S21 	
	m_devices21.ReleaseBuffer();
	m_s21.ReleaseBuffer();
		//得到扫描点数
	status = viPrintf(analyzer, ":SENSe1:SWEep:POIN?\n");
	status = viRead(analyzer, rd_Buf_Data, 30, &retCnt);
	rd_Buf_Data[retCnt] = 0;
	char *d = (char *)rd_Buf_Data;
	CString ls = d;
	CString ms;
	GetDlgItem(IDC_EDIT12)->GetWindowText(ms);
	ms = ":" + ms;
	ms = ms + "\n";
	status = viPrintf(analyzer, ":SENSe1:SWEep:GROups:COUNt 1\n");
	status = viPrintf(analyzer, ":SENS:SWE:MODE GROups\n");
	status = viPrintf(analyzer,ms.GetBuffer());
	ms.ReleaseBuffer();
	status = viRead(analyzer, rd_Buf_Data, 1000000, &retCnt);
	m_retCnt = retCnt;
	if(readtype==0){
		GetDlgItem(IDC_STATIC2)->SetWindowText(ls);
		char saveFilter[] = "TXT File(*.txt)|*.txt|";
		CString PathName;
		CFileDialog FileDlg(FALSE, "txt", NULL, OFN_OVERWRITEPROMPT, saveFilter);

		if (FileDlg.DoModal() == IDOK) {
			PathName = FileDlg.GetPathName();
			Savedata(PathName);
		}
	}
}

void CNetanDlg::Savedata(CString PathName) {
	CFile tgtfile;
	if (tgtfile.Open(PathName, CFile::modeCreate | CFile::modeWrite) == FALSE) {
		return;
	}
	BYTE *m_wt = new BYTE[m_retCnt*1.1 + 10];
	int p = 0;
	for (int i = 0; i < m_retCnt; i++) {
		m_wt[p++] = rd_Buf_Data[i];
		if(i%40==39 && i< (m_retCnt-1)) 
			m_wt[p++] = 10;

	}
	tgtfile.Write(m_wt, p);
	tgtfile.Close();
	delete[] m_wt;
}

void CNetanDlg::OnReaddata()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	Readdata(0);
}


void CNetanDlg::OnSetpower()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	ViStatus status;
	ViUInt32 retCnt;
	CString s;

	//选择测量
	CString m_s21;
	m_s21.Format(":CALCulate:PARameter:SELect '	%s'\n", m_devices21.GetBuffer());
	status = viPrintf(analyzer, m_s21.GetBuffer());//CH1_WIN1_LINE1_PARAM1,S21,CH1_WIN1_LINE1,S21 	
	m_devices21.ReleaseBuffer();
	m_s21.ReleaseBuffer();
	GetDlgItem(IDC_EDIT2)->GetWindowText(s);
	sprintf(buff, ":SOUR:POW %sdBm\n", s.GetBuffer());
	s.ReleaseBuffer();
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	status = status;
}

void CNetanDlg::OnSetlen()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	ViStatus status;
	ViUInt32 retCnt;

	//选择测量
	CString m_s21;
	m_s21.Format(":CALCulate:PARameter:SELect '	%s'\n", m_devices21.GetBuffer());
	status = viPrintf(analyzer, m_s21.GetBuffer());//CH1_WIN1_LINE1_PARAM1,S21,CH1_WIN1_LINE1,S21 	
	m_devices21.ReleaseBuffer();
	m_s21.ReleaseBuffer();
	if (m_numsel == 0) {
		CString ms;
		GetDlgItem(IDC_EDIT10)->GetWindowText(ms);
		int pnum = atoi(ms);
		if (pnum < 1) pnum = 1;
		if (pnum > 32001)  pnum = 32001;
		sprintf(buff, ":SENSe1:SWEep:POINts %d \n", pnum);
	}
	else{
		sprintf(buff, ":SENSe1:SWEep:POINts %d \n", m_cedatanum[m_numsel]);
	}
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
}

void CNetanDlg::OnSet()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	ViStatus status;
	ViUInt32 retCnt;
	//选择测量
	CString m_s21;
	m_s21.Format(":CALC:PAR:SEL '	%s'\n", m_devices21.GetBuffer());
	status = viPrintf(analyzer, m_s21.GetBuffer());//CH1_WIN1_LINE1_PARAM1,S21,CH1_WIN1_LINE1,S21 	
	m_devices21.ReleaseBuffer();
	m_s21.ReleaseBuffer();
	if(m_stpulse<10)
		sprintf(buff, ":SENS:FREQ:STAR %5.2fe9\n", m_stpulse);
	else if (m_stpulse < 100)
		sprintf(buff, ":SENS:FREQ:STAR %5.2fe10\n", m_stpulse/10);
	else
		sprintf(buff, ":SENS:FREQ:STAR %5.2fe11\n", m_stpulse / 10);
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);

	if (m_enpulse < 10)
		sprintf(buff, ":SENS:FREQ:STOP %5.2fe9\n", m_enpulse);
	else if (m_stpulse < 100)
		sprintf(buff, ":SENS:FREQ:STOP %5.2fe10\n", m_enpulse/10);
	else 
		sprintf(buff, ":SENS:FREQ:STOP %5.2fe11\n", m_enpulse / 100);
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	m_setstpulse = m_stpulse; m_setenpulse = m_enpulse;
}

void CNetanDlg::OnCbnSelchangeCombo1()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	m_numsel = m_comb1.GetCurSel();
}

void CNetanDlg::OnCbnSelchangeCombo2()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData();
	m_formatsel = m_comb2.GetCurSel();
	if (m_formatsel < 0) m_formatsel = 0;
	if (m_formatsel >11) m_formatsel = 11;
}
int m_setformat = 1;
void CNetanDlg::OnCmeasure()
{
	// TODO: 在此添加控件通知处理程序代码
	ViStatus status;
	ViUInt32 retCnt;
	//创建测量，测量名称为“CH1_WIN1_LINE1”，参数为“A/R1”,源端口为1。
	CString ms[3];
	GetDlgItem(IDC_EDIT7)->GetWindowText(ms[0]);
	GetDlgItem(IDC_EDIT8)->GetWindowText(ms[1]);
	GetDlgItem(IDC_EDIT9)->GetWindowText(ms[2]);
	sprintf(buff, " :CALC:PAR:DEF:EXT \"%s\", '%s'\n", ms[0].GetBuffer(), ms[1].GetBuffer());
	
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	//
	if(m_setformat){
		CString m_format = m_formatstr[m_formatsel];// "MLOG";
		sprintf(buff, ":CALCulate1:FORMat %s\n ", m_format.GetBuffer());
		status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
		m_format.ReleaseBuffer();
	}
	//打开窗口1-若是新窗口则创建之。
	sprintf(buff, ":DISPlay:WINDow1:STATE ON \n");
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	//在窗口1中轨迹2上显示测量。
	int trac = atoi(ms[2]);
	if (trac < 1) trac = 1;
	if(trac>4)  trac = 4;
	sprintf(buff, ":DISP:WIND1:TRAC%d:FEED '%s' \n", trac,ms[0].GetBuffer());//CH1_WIN1_LINE1
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	//选择测量
	sprintf(buff, ":CALC:PAR:SEL \"%s\" \n", ms[0].GetBuffer());//CH1_WIN1_LINE1
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	ms[0].ReleaseBuffer();
	ms[1].ReleaseBuffer();
	//ms[2].ReleaseBuffer();
}

void CNetanDlg::DeleteMeasurement()
{
	ViStatus status;
	ViUInt32 retCnt;
	CString ms;
	GetDlgItem(IDC_EDIT7)->GetWindowText(ms);
	//删除测量名称为“CH1_WIN1_LINE1”的测量
	sprintf(buff, ":CALC:PAR:DEL \"%s\"\n", ms.GetBuffer());
	status = viWrite(analyzer, (ViBuf)buff, strlen(buff), &retCnt);
	ms.ReleaseBuffer();
}

void CNetanDlg::OnBnClickedButton6()
{
	// TODO: 在此添加控件通知处理程序代码
	DeleteMeasurement();
}
