#pragma once


// CPlatformDlg 对话框
//#include "PulsecheckView.h"
class CPlatformDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CPlatformDlg)

public:
	CPlatformDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~CPlatformDlg();
	
// 对话框数据
	enum { IDD = IDD_PLATFORMDLG};
	CComboBox m_comb1;
	int m_scanmode;
	int m_delaytime;
	double m_mst[3], m_men[3], m_mspan[3], m_mpos[3];
	int m_stepnum[3], m_mpulse[3], m_mspeed[3];
	CRect m_connectdisrect;
	COLORREF m_gColor;
	COLORREF m_rColor;
	void Drawconnect();
	void Backward(int m);
	void Forkward(int m);
	void Home(int m);
	void Stop(int m);
	void Moveto(int m,double pos);
	virtual BOOL Create();//LPCTSTR lpszTemplateName, CWnd* pParentWnd = NULL);
	virtual void PostNcDestroy();
	afx_msg void OnClose();
protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnCbnSelchangeCombo1();
	afx_msg void OnSet();
	afx_msg void OnGox1();
	afx_msg void OnGox0();
	afx_msg void OnHomex();
	afx_msg void OnStopx();
	afx_msg void OnMovex();

	afx_msg void OnGoy1();
	afx_msg void OnGoy0();
	afx_msg void OnHomey();
	afx_msg void OnStopy();
	afx_msg void OnMovey();

	afx_msg void OnGoz1();
	afx_msg void OnGoz0();
	afx_msg void OnHomez();
	afx_msg void OnStopz();
	afx_msg void OnMovez();
	afx_msg void OnSetpath();
	afx_msg void OnStop3d();
	afx_msg void OnStart3d();
};
