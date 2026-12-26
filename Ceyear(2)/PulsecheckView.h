
// PulsecheckView.h : CPulsecheckView 类的接口
//

#pragma once

#include "resource.h"

class CPulsecheckView : public CFormView
{
protected: // 仅从序列化创建
	CPulsecheckView();
	DECLARE_DYNCREATE(CPulsecheckView)

public:
	enum{ IDD = IDD_PULSECHECK_FORM };
	int m_connect;
	int m_netComstatus0;
	double mratio;
	int m_scanmode,m_3dscan;
	int m_movestep;
	DWORD m_movestart;
	//
	CString m_info;
	CString Dataroute, Acqroute;//data pulse
	void SetSavePath();
	int m_total;
	int m_span;
	CPoint *m_pt;
	//
	void DrawTitle();
	void DrawPic(int dm=0);	
	void Readdata(CString PathName);
	void Getcedata(char *d, int len);
	int m_pst[3],m_curaxis[2],m_videonum[2],m_curstep,m_totalstep, m_mpulse[3];//步数
	int m_xst, m_yst, m_xnum, m_ynum,m_xspan,m_yspan;
	int m_targetpos[3],m_oldtargetpos[3];
	void GetTargetpos(int step);
	void Saveamp(CString PathName);
	int m_curdatanum;
	CString m_curname;//
	void MoveStep();//m_oldtargetpos to m_targetpos
	int IsAxisMove();
	void ShowMoveCount();
	void SetScaninfo(CString info);
	void SaveScaninfo();

	void HandleAcquire();
	//3d
	int m_zst,  m_znum,  m_zspan,m_curzstep, m_totalzstep;
	void Start3dscan();
	void Stop3dscan();
	void HandlezAcquire();
	void GetTargetzpos(int step);
	void MovezStep();//m_oldtargetpos to m_targetpos
// 特性
public:
	CPulsecheckDoc* GetDocument() const;

// 操作
public:
	void AdjustPos();
// 重写
public:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持
	virtual void OnInitialUpdate(); // 构造后第一次调用

// 实现
public:
	virtual ~CPulsecheckView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif
	virtual void OnDraw(CDC* pDC);
protected:
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedButton1();
	afx_msg void OnConnect();
	afx_msg void OnStart();
	afx_msg void OnStop();
	afx_msg void OnPrev();
	afx_msg void OnPrev2();
	afx_msg LRESULT OnGetData(WPARAM wParam,LPARAM lParam);
	afx_msg void OnSavedata();
	afx_msg void OnLoaddata();
	afx_msg void OnTest();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnFreeze();
	afx_msg void OnUpdateFreeze(CCmdUI *pCmdUI);
	afx_msg void OnBnClickedSave();
	afx_msg void OnBnClickedLord();
	afx_msg void OnNetset();
	afx_msg void OnPlatform();
	afx_msg void OnNetan();
	afx_msg void OnStart3d();
	afx_msg void OnStop3d();
};

#ifndef _DEBUG  // PulsecheckView.cpp 中的调试版本
inline CPulsecheckDoc* CPulsecheckView::GetDocument() const
   { return reinterpret_cast<CPulsecheckDoc*>(m_pDocument); }
#endif

