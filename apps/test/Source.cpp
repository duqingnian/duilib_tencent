#include <UIlib.h>
#include "resource.h"
using namespace DuiLib;
class CIMWnd final : public DuiLib::WindowImplBase {
public:
	static CIMWnd& GetInst();

	LPCTSTR GetWindowClassName() const override { return _T("IMWnd"); }
	DuiLib::CDuiString GetSkinFolder() override { return _T("imskin\\"); }
	DuiLib::CDuiString GetSkinFile()   override { return _T("frame.xml"); }
	LRESULT OnCreate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) override;

	void InitWindow() override;
	void Notify(DuiLib::TNotifyUI& msg) override;
	void OnFinalMessage(HWND) override;

	void Init();

private:
	CIMWnd() = default;
	CIMWnd(const CIMWnd&) = delete;
	CIMWnd& operator=(const CIMWnd&) = delete;

private:
	CEditUI* m_edit = nullptr;
	CLabelUI* m_label = nullptr;
};


CIMWnd& CIMWnd::GetInst() {
	static CIMWnd s;
	return s;
}

LRESULT CIMWnd::OnCreate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) {
	m_pm.GetShadow()->ShowShadow(true);

	HINSTANCE hi = CPaintManagerUI::GetInstance();

	// 大图标（标题栏/Alt-Tab）
	HICON hBig = (HICON)::LoadImage(
		hi, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON,
		::GetSystemMetrics(SM_CXICON), ::GetSystemMetrics(SM_CYICON),
		LR_DEFAULTCOLOR
	);
	if (hBig) ::SendMessage(m_hWnd, WM_SETICON, ICON_BIG, (LPARAM)hBig);

	// 小图标（任务栏按钮/对话框标题小图标）
	HICON hSmall = (HICON)::LoadImage(
		hi, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON,
		::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON),
		LR_DEFAULTCOLOR
	);
	if (hSmall) ::SendMessage(m_hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hSmall);

	return WindowImplBase::OnCreate(uMsg, wParam, lParam, bHandled);
}

void CIMWnd::Init() {}

void CIMWnd::InitWindow() {
	m_edit = static_cast<CEditUI*>(m_pm.FindControl(_T("input_edit")));
	m_label = static_cast<CLabelUI*>(m_pm.FindControl(_T("output_label")));

	// 代码设置阴影效果
	/*
	if (auto* sh = m_pm.GetShadow()) 
	{
		int dpi = CDPI::GetMainMonitorDPI();
		auto sc = [dpi](int v) { return MulDiv(v, dpi, 96); };

		sh->SetSize(sc(5));
		sh->SetSharpness(4);
		sh->SetDarkness(50);
		sh->ShowShadow(true);
	}
	*/

	if (auto* sh = m_pm.GetShadow()) {
		sh->ShowShadow(true);
		sh->SetImage(_T("images\\shadow_ux_3px_dark90.png"));
		RECT rc = { 8,8,8,8 };
		sh->SetShadowCorner(rc);
		sh->SetSize(6);
	}

}

void CIMWnd::Notify(TNotifyUI& msg) {
	__super::Notify(msg);
	if (msg.sType != DUI_MSGTYPE_CLICK || !msg.pSender) return;

	const CDuiString& name = msg.pSender->GetName();
	if (name == _T("submit_btn")) {
		if (m_edit && m_label) {
			m_label->SetText(m_edit->GetText());
		}
		return;
	}

	if (name == _T("closebtn")) {
		Close(); // 销毁窗口（触发 OnFinalMessage）
		return;
	}
	else if (name == _T("minbtn")) {
		SendMessage(WM_SYSCOMMAND, SC_MINIMIZE, 0);
	}
	else if (name == _T("maxbtn")) {
		SendMessage(WM_SYSCOMMAND, SC_MAXIMIZE, 0);
		if (auto* r = m_pm.FindControl(_T("maxrestorebtn"))) r->SetVisible(true);
		msg.pSender->SetVisible(false);
	}
	else if (name == _T("maxrestorebtn")) {
		SendMessage(WM_SYSCOMMAND, SC_RESTORE, 0);
		if (auto* m = m_pm.FindControl(_T("maxbtn"))) m->SetVisible(true);
		msg.pSender->SetVisible(false);
	}
}


void CIMWnd::OnFinalMessage(HWND) {
	::PostQuitMessage(0);
}

int APIENTRY WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) 
{
	CPaintManagerUI::SetInstance(hInst);

	std::string resource_type = "UILIB_ZIP";


	if ("UILIB_ZIPRESOURCE" == resource_type)
	{
		CPaintManagerUI::SetResourceType(UILIB_ZIPRESOURCE); // 来自资源的 zip
		HINSTANCE hi = CPaintManagerUI::GetInstance();
		HRSRC hRes = FindResource(hi, MAKEINTRESOURCE(IDR_ZIPRES1), RT_RCDATA);
		if (!hRes) return 1;
		HGLOBAL hData = LoadResource(hi, hRes);
		if (!hData) return 2;
		DWORD len = SizeofResource(hi, hRes);
		void* p = LockResource(hData);
		if (!p || !len) return 3;

		CPaintManagerUI::SetResourceZip(p, len, _T("duilib.dev"));//第三个参数为密码
	}
	else 
	{
		CPaintManagerUI::SetResourceType(UILIB_FILE);
	}

	::OleInitialize(nullptr);
	::CoInitialize(nullptr);

	CIMWnd& wnd = CIMWnd::GetInst();
	HWND h = wnd.Create(NULL, _T("IMApp"), UI_WNDSTYLE_FRAME, 0);
	if (!h) return 3;

	wnd.CenterWindow();
	wnd.ShowWindow(true, true);

	CPaintManagerUI::MessageLoop();

	::CoUninitialize();
	::OleUninitialize();
	return 0;
}

