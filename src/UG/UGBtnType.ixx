module;

/*************************************************************************
				Class Implementation : CUGButtonType
**************************************************************************
	Purpose
		The CUGButtonType class is standard button cell type in the
		Ultimate Grid control.

		By default an instance of this class is created and added, and
		can be used without any additional coding.

		To use this cell type all you have to do is set any cell's cell type
		property to UGCT_BUTTON.

		Extended styles
			None

		Notifications sent to the OnCellTypeNotify:
			UGCT_BUTTON		- provides information that the user has
									  changed the state of the check box

*************************************************************************/


#include "../os_minimal.h"
#include <d2d1.h>
#include "ugdefine.h"

export module Xe.UGButtonType;

import std;
import Xe.UIcolorsIF;
import Xe.UGGridInfoIF;
import Xe.UGCelTyp;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

export class CUGButtonType : public CUGCellType
{
	CUGCell m_cell;

	bool m_isLeftMouseButtonDown = false;

public:
	CUGButtonType()
	{
		// make sure that user cannot start edit this cell type
		m_canTextEdit = FALSE;
		// also, this cell type cannot overlap
		m_canOverLap = FALSE;
	}

	~CUGButtonType()
	{
	}

	/***************************************************
	GetName  - overloaded CUGCellType::GetName
			Returns a readable name for the cell type.

		**See CUGCellType::GetName for more details
		about this function

	Params:
		<none>
	Return:
		LPCTSTR representation of the user friendly
				cell type name
	***************************************************/
	virtual LPCTSTR GetName()
	{
		return L"Button";
	}

	/***************************************************
	GetUGID  - overloaded CUGCellType::GetUGID
		Returns a GUID for the cell type, this number
		is unique for each cell type and never changes.
		This number can be used to find the cell types
		added to this instance of the Ultimate Grid.

		**See CUGCellType::GetUGID for more details
		about this function

	Params:
		<none>
	Returns:
		UGID (which is actually a GUID)
	***************************************************/
	virtual LPCUGID GetUGID()
	{
		static const UGID ugid = { 0x93aab8d0, 0xf749, 0x11d0,
								{ 0x9c, 0x7f, 0x0, 0x80, 0xc8,
								0x3f, 0x71, 0x3f } };

		return &ugid;
	}

	/***************************************************
	OnDClicked  - overloaded CUGCellType::OnDClicked
		The check box does not have a special behaviour
		when it comes to the double click event.  It does
		however pass handling of this event to the
		OnLClicked virtual function.

		**See CUGCellType::OnDClicked for more details
		about this function

	Params:
		col - column that was clicked in
		row - row that was clicked in
		rect - rectangle of the cell that was clicked in
		point - point where the mouse was clicked
	Return:
		TRUE - if the event was processed
		FALSE - if the event was not
	***************************************************/
	virtual BOOL OnDClicked(int col, long row, RECT* rect, POINT* point)
	{
		return OnLClicked(col, row, 1, rect, point);
	}

	/***************************************************
	OnLClicked  - overloaded CUGCellType::OnLClicked
		**See CUGCellType::OnLClicked for more details
		about this function

	Params:
		col - column that was clicked in
		row - row that was clicked in
		rect - rectangle of the cell that was clicked in
		point - point where the mouse was clicked
	Return:
		TRUE - if the event was processed
		FALSE - if the event was not
	***************************************************/
	virtual BOOL OnLClicked(int col, long row, int updn, RECT* rect, POINT* point)
	{
		m_GI->GetCellIndirect(col, row, &m_cell);

		// If the cell is read only, user should not be
		// allowed to change the state of the check.
		if (m_cell.GetReadOnly() == TRUE)
		{
			return FALSE;
		}

		if (_IsPointInButtonRect(col, row, point))
		{
			if (updn)	// L mouse button down?
			{
				m_isLeftMouseButtonDown = true;
			}
			else		// L mouse button up.
			{
				_SendButtonClickedNotify(col, row);
			}
			m_GI->RedrawCell(col, row);	// redraw the cell to reflect the changes.
			return TRUE;
		}
		return FALSE;
	}

	/***************************************************
	OnMouseMove
		This function is called when the mouse  is over
		a cell of this celltype.
	Params:
		col - column that the mouse is over
		row - row that the mouse is over
		point - point where the mouse is
		flags - mouse move flags (see WM_MOUSEMOVE)
	Return:
		TRUE - if the event was processed
		FALSE - if the event was not
	****************************************************/
	virtual BOOL OnMouseMove(int col, long row, POINT* point, UINT flags)
	{
		UNREFERENCED_PARAMETER(*point);
		UNREFERENCED_PARAMETER(flags);
		bool isLbtnDown = (flags & MK_LBUTTON) != 0;
		if (m_isLeftMouseButtonDown && !isLbtnDown)
		{
			m_isLeftMouseButtonDown = false;
		}
		if (!_IsPointInButtonRect(col, row, point))
		{
			m_GI->SetMouseOverCell(-100, -100);	// Don't want to show the button in "hover" state.
		}
		m_GI->RedrawCell(col, row);
		return FALSE;
	}

	/***************************************************
	OnCharDown  - overloaded CUGCellType::OnCharDown
		This function is called when a cell of this type
		has focus and a printable key is pressed.(WM_CHARDOWN)
		If the user has pressed SPACE bar than the check box
		cell type will interpret it as if the user wanted to
		change the state of the check box.

		**See CUGCellType::OnCharDown for more details
		about this function

	Params:
		col - column that has focus
		row - row that has focus
		vcKey - pointer to the virtual key code,
				of the key that was pressed.
	Return:
		TRUE - if the event was processed
		FALSE - if the event was not
	***************************************************/
	virtual BOOL OnCharDown(int col, long row, UINT* vcKey)
	{
		m_GI->GetCellIndirect(col, row, &m_cell);

		if (*vcKey == VK_SPACE && m_cell.GetReadOnly() == FALSE)
		{
			_SendButtonClickedNotify(col, row);
			m_GI->RedrawCell(col, row);
			return TRUE;
		}
		return FALSE;
	}

	/***************************************************
	OnDraw  - overloaded CUGCellType::OnDraw
		This function will draw the checkbox according to
		the extended style for the checkbox.

		**See CUGCellType::OnDraw for more details
		about this function

	Params
		dc		- device context to draw the cell with
		rect	- rectangle to draw the cell in
		col		- column that is being drawn
		row		- row that is being drawn
		cell	- cell that is being drawn
		selected- TRUE if the cell is selected, otherwise FALSE
		current - TRUE if the cell is the current cell, otherwise FALSE
	Return
		<none>
	****************************************************/
	virtual void OnDraw(CXeD2DRenderContext* pRctx, EXE_FONT eFont, RECT* rect, int col, long row, CUGCell* cell, int selected, int current)
	{
		ID2D1RenderTarget* pRT = pRctx->m_pCurrentRT;

		// draw border of the cell using build-in routine
		DrawBorder(pRctx, rect, rect, cell);

		bool isMouseOverCell = col == m_GI->GetMouseOverCol() && row == m_GI->GetMouseOverRow();
		bool isLbtnDown = isMouseOverCell && m_isLeftMouseButtonDown;

		std::wstring str = _GetButtonText(col, row);
		D2D1_ROUNDED_RECT rcF = _CalculateButtonRect(pRctx->m_dpi, eFont, rect, str);
		pRctx->_DrawButton(pRT, rcF, str,
				/*isAct*/ false, /*isEna*/ true, /*isDown*/ isLbtnDown, /*isHovering*/ isMouseOverCell);
	}

	/****************************************************
	GetBestSize
		Returns the best (nominal) size for a cell using
		the button celltype, with the given cell properties.
	Params:
		dc		- device context to use to calc the size on
		size	- return the best size in this param
		cell	- pointer to a cell object to use for the calc.
	Return:
		<none>
	*****************************************************/
	virtual void GetBestSize(CSize* size, CUGCell* cell)
	{
		//get the best size
		XeDPI dpi(::GetDpiForWindow(m_GI->CtrlWnd()));
		CSize tempSize = m_GI->GetXeUI()->GetTextSizeW(dpi, EXE_FONT::eUI_Font, cell->GetLabelText());

		//use margins
		tempSize.cx += dpi.size_to_pixels(12);
		tempSize.cy += 2;

		*size = tempSize;
	}

protected:
	void _SendButtonClickedNotify(int col, long row)
	{
		// notify the CUGCtrl derived class that the button was clicked.
		m_GI->SetCell(col, row, &m_cell);
		OnCellTypeNotify(m_ID, col, row, UGCT_BUTTON, 0);
		m_GI->SetMouseOverCell(-100, -100);	// Don't want to show the button in "hover" state.
		m_isLeftMouseButtonDown = false;
	}

	D2D1_ROUNDED_RECT _CalculateButtonRect(XeDPI dpi, EXE_FONT eFont, RECT* rect, const std::wstring& str)
	{
		CXeUIcolorsIF* pXeUI = m_GI->GetXeUI();
		CSize text_size = pXeUI->GetTextSizeW(dpi, eFont, str.c_str());
		int margin = dpi.size_to_pixels(6);
		D2D1_RECT_F rcCellF = RectFfromRect(*rect);
		D2D1_ROUNDED_RECT rcF = SetRR(rcCellF.left, rcCellF.top,
				(float)text_size.cx + margin * 2, HeightOf(rcCellF), 3.0f);
		CenterRectFInRectF(rcF.rect, rcCellF, true, false);
		return rcF;
	}

	std::wstring _GetButtonText(int col, long row)
	{
		m_GI->GetCellIndirect(col, row, &m_cell);
		const wchar_t* pStr = m_cell.GetLabelText();
		if (!pStr)
		{
			return std::wstring();
		}
		return std::wstring{ pStr };
	}

	bool _IsPointInButtonRect(int col, long row, POINT * point)
	{
		std::wstring str = _GetButtonText(col, row);
		RECT cellRect;
		m_GI->GetCellRect(col, row, &cellRect);
		XeDPI dpi(::GetDpiForWindow(m_GI->CtrlWnd()));
		D2D1_ROUNDED_RECT rcF = _CalculateButtonRect(dpi, EXE_FONT::eUI_Font, &cellRect, str);
		D2D1_POINT_2F pt{ (float)point->x, (float)point->y };
		return PointFInRectF(rcF.rect, pt);
	}
};

