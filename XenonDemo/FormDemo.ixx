module;

#include "os_minimal.h"
#include "XeResource.h"
#include "resource.h"

export module Demo.Form;

import std;
import Xe.FormBase;
import Demo.ViewManager_IF;

export class CDemoForm : public CXeFormBase
{
protected:
	CViewManagerDemoIF* m_pDemoVwMgr = nullptr;

	std::wstring m_viewname = L"Form demo", m_description = L"Form demo - view with controls (dialog)";

public:
	CDemoForm(CViewManagerDemoIF* pVwMgr, dsid_t dsId, HWND hWndParent)
			: CXeFormBase(IDD_FORMVIEW, pVwMgr, dsId, hWndParent), m_pDemoVwMgr(pVwMgr)
	{
		m_map.ON_NOTIFY(0x3101, IDC_COLOR1, [this](NMHDR* pNmHdr, LRESULT* pResult) { OnColorPicker1SelColor(pNmHdr, pResult); });
	}

#pragma region CXeFileVwIF_impl
	virtual std::wstring GetViewName() const override { return m_viewname; }
	virtual std::wstring GetPathName() const override { return m_description; }
	virtual std::wstring GetTooltipForTab() override { return m_description; }
#pragma endregion CXeFileVwIF_impl

protected:
	void OnColorPicker1SelColor(NMHDR* pNmHdr, LRESULT* pResult)
	{

	}
};

