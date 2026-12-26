
// netDataAcquisition.h: PROJECT_NAME 应用程序的主头文件
//

#pragma once

struct DevStatus {
	int axispos[3];//位置的脉冲数 
	int m_dir[3];//方向 1 从左向右 0 从右向左
	int m_status[3];//状态 1 移动中 0 停止
};
#ifdef __cplusplus
extern "C" {
#endif
	void WINAPI InitNetNWnd(void);//初始化各种设置，最先执行，必须执行
	void  WINAPI NetForwardn(int m, int  n);////m号轴向前移动n个脉冲
	void  WINAPI NetBackwardn(int m, int  n);// m号轴向后移动n个脉冲
	void WINAPI NetInitCount();//初始化计数
	void WINAPI ShowNetNWnd(void);//显示测试对话框
	int* WINAPI Getmovecount();//移动步数
	void WINAPI NetSetSpeed(int m, int speed);//设置速度
	void WINAPI NetBackward(int m);
	void WINAPI 	NetForward(int m);//m号轴向前移动 
	void 	WINAPI NetStop(int m);//停止m号轴 
	void WINAPI 	NetMoveto(int m, int pos);//m号轴移动到目标位置
	DevStatus WINAPI GetDevStatus();//获取设备状态
	void WINAPI NetGetStatus();//获取状态
	void WINAPI NetRevUDPPacket();//获取网络包
	DWORD WINAPI GetnetComstatus();//获取网络状态
	void WINAPI ShowNetsel();//显示网络设置对话框
	//void WINAPI NetNWndSet100V();//设置高压为100V
	//void WINAPI ScanStart();//扫描开始
	//void WINAPI ScanEnd();// 停止扫描
	//void WINAPI Savedata();//保存当前数据为txt文本 缺省文件名为当前时间
	//int WINAPI GetscanData(short *&d);//输入为短整型指针  输出d为Z扫描数据 长度为7501个short(两位短整型) 返回为为当前收到的第几组数据
	//int WINAPI GetscanData(short *d);//labview 输入长度为7501的短整型数组d  输出d为Z扫描数据 长度为7501个short(两位短整型) 返回为为当前收到的第几组数据
	//void WINAPI Saveavgdata(int n);//输入平均次数 次数到后会弹出对话框保存数据
	//int WINAPI Getavgnum();//得到当前开始平均的次数 平均结束后返回-1
	//void WINAPI Setscandir(int dir);//设置扫描方向
#ifdef __cplusplus
}
#endif

