
// visatestDlg.h : 头文件
//

#pragma once
#include "visa.h"
// CvisatestDlg 对话框
class CNetanDlg : public CDialogEx
{
// 构造
public:
	CNetanDlg(CWnd* pParent = NULL);	// 标准构造函数
	virtual ~CNetanDlg();
// 对话框数据
	enum { IDD = IDD_NETANDLG	};

	virtual BOOL Create();//LPCTSTR lpszTemplateName, CWnd* pParentWnd = NULL);
	virtual void PostNcDestroy();
	afx_msg void OnClose();
	int m_power;
	double m_stpulse, m_enpulse;
	double m_setstpulse, m_setenpulse;
	int m_autoconnect,m_numsel,m_formatsel;
	void Readdata(int readtype);//0 test 
	CString m_address,m_devices21;
	CComboBox m_comb1, m_comb2;
	ViByte *rd_Buf_Data;
	ViUInt32 m_retCnt;
	void Savedata(CString PathName);
	void DeleteMeasurement();
	//void Readdata();
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持

// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedButton1();
	afx_msg void OnBnClickedButton2();
	afx_msg void OnReaddata();
	afx_msg void OnSet();
	afx_msg void OnCbnSelchangeCombo1();
	afx_msg void OnSetpower();
	afx_msg void OnSetlen();
	afx_msg void OnCmeasure();
	afx_msg void OnCbnSelchangeCombo2();
	afx_msg void OnBnClickedButton6();
};
