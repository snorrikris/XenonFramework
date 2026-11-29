module;

#include "os_minimal.h"
#include <functional>
#include <map>
#include <vector>
#include "XeAssert.h"

export module Xe.MessageMap;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

export typedef std::function<void()> OnCommandCallbackFunc;
export typedef std::function<void(WORD id)> OnCommandRangeCallbackFunc;
export typedef std::function<bool()> OnCommandExCallbackFunc;
export typedef std::function<bool(WORD id)> OnCommandExRangeCallbackFunc;

struct range_item_base
{
	WORD id_first_, id_last_;
	range_item_base(WORD id, WORD id_last) : id_first_{id}, id_last_{id_last} {}

	bool is_in_range(WORD id) const { return id >= id_first_ && id <= id_last_; }

	bool is_overlap(WORD id_first, WORD id_last) const
	{
		return (id_first >= id_first_ && id_first <= id_last_) || (id_last >= id_first_ && id_last <= id_last_);
	}
};

struct OnCommandRangeItem : public range_item_base
{
	OnCommandRangeCallbackFunc func_;

	OnCommandRangeItem(WORD id, WORD id_last, OnCommandRangeCallbackFunc func)
			: range_item_base(id, id_last), func_{func} {}
};

struct OnCommandExRangeItem : public range_item_base
{
	OnCommandExRangeCallbackFunc func_;

	OnCommandExRangeItem(WORD id, WORD id_last, OnCommandExRangeCallbackFunc func)
			: range_item_base(id, id_last), func_{func} {}
};

struct OnControlItem
{
	WORD wNotifyCode_, id_;
	OnCommandCallbackFunc func_;

	OnControlItem(WORD wNotifyCode, WORD id, OnCommandCallbackFunc func)
			: wNotifyCode_{wNotifyCode}, id_{id}, func_{func} {}

	bool is_match(WORD wNotifyCode, WORD id) const { return wNotifyCode_ == wNotifyCode && id_ == id; }
	bool is_in_range(WORD id_first, WORD id_last) const { return id_ >= id_first && id_ <= id_last; }
};

struct OnControlRangeItem : public range_item_base
{
	WORD wNotifyCode_;
	OnCommandRangeCallbackFunc func_;

	OnControlRangeItem(WORD wNotifyCode, WORD id, WORD id_last, OnCommandRangeCallbackFunc func)
			: range_item_base(id, id_last), wNotifyCode_{wNotifyCode}, func_{ func } {}
};

// Message map - to (partially) replace MFC message map.
// see: C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\atlmfc\include\afxmsg_.h
export class XeMessageMap
{
protected:
	// WM_COMMAND handlers.
	std::map<WORD, OnCommandCallbackFunc>		m_on_command;
	std::map<WORD, OnCommandExCallbackFunc>		m_on_command_ex;

	std::vector<OnCommandRangeItem>				m_on_command_range;
	std::vector<OnCommandExRangeItem>			m_on_command_ex_range;

	std::vector<OnControlItem>					m_on_control;
	std::vector<OnControlRangeItem>				m_on_control_range;

#pragma region add_to_map
public:
	// WM_COMMAND + BN_CLICKED
	void ON_COMMAND(WORD id, OnCommandCallbackFunc func)
	{
		XeASSERT(!is_id_already_used_ON_COMMAND_(id));
		m_on_command[id] = func;
	}

	void ON_COMMAND_RANGE(WORD id, WORD idLast, OnCommandRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_COMMAND_RANGE_(id, idLast));
		m_on_command_range.push_back(OnCommandRangeItem(id, idLast, func));
	}

	void ON_COMMAND_EX(WORD id, OnCommandExCallbackFunc func)
	{
		XeASSERT(!is_id_already_used_ON_COMMAND_(id));
		m_on_command_ex[id] = func;
	}

	void ON_COMMAND_EX_RANGE(WORD id, WORD idLast, OnCommandExRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_COMMAND_RANGE_(id, idLast));
		m_on_command_ex_range.push_back(OnCommandExRangeItem(id, idLast, func));
	}

	// for general controls - WM_COMMAND + notify code.
	void ON_CONTROL(WORD wNotifyCode, WORD id, OnCommandCallbackFunc func)
	{
		XeASSERT(!is_id_and_code_already_used_ON_CONTROL_(wNotifyCode, id));
		m_on_control.push_back(OnControlItem(wNotifyCode, id, func));
	}

	void ON_CONTROL_RANGE(WORD wNotifyCode, WORD id, WORD idLast, OnCommandRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_and_code_already_used_ON_CONTROL_RANGE_(wNotifyCode, id, idLast));
		m_on_control_range.push_back(OnControlRangeItem(wNotifyCode, id, idLast, func));
	}
#pragma endregion add_to_map

#pragma region call_map_function
public:
	bool handle_WM_COMMAND(WORD wSource, WORD wID, HWND sender) const
	{
		if (wSource == BN_CLICKED)
		{
			const OnCommandRangeItem* item = find_command_range(wID);
			if (item)
			{
				item->func_(wID);
				return true;
			}
			const OnCommandExRangeItem* item_ex = find_command_ex_range(wID);
			if (item_ex)
			{
				return item_ex->func_(wID);
			}
			auto it = m_on_command.find(wID);
			if (it != m_on_command.end())
			{
				it->second();
				return true;
			}
			auto it_ex = m_on_command_ex.find(wID);
			if (it_ex != m_on_command_ex.end())
			{
				return it_ex->second();
			}
		}
		else
		{
			const OnControlRangeItem* control_range_item = find_control_range_item(wSource, wID);
			if (control_range_item)
			{
				control_range_item->func_(wID);
				return true;
			}
			const OnControlItem* control_item = find_control_item(wSource, wID);
			if (control_item)
			{
				control_item->func_();
				return true;
			}
		}
		return false;
	}
#pragma endregion call_map_function

protected:
	const OnCommandRangeItem* find_command_range(WORD id) const
	{
		auto it = std::find_if(m_on_command_range.begin(), m_on_command_range.end(),
				[&](const OnCommandRangeItem& item) { return item.is_in_range(id); });
		return it != m_on_command_range.end() ? &(*it) : nullptr;
	}
	const OnCommandExRangeItem* find_command_ex_range(WORD id) const
	{
		auto it = std::find_if(m_on_command_ex_range.begin(), m_on_command_ex_range.end(),
				[&](const OnCommandExRangeItem& item) { return item.is_in_range(id); });
		return it != m_on_command_ex_range.end() ? &(*it) : nullptr;
	}

	const OnControlItem* find_control_item(WORD wNotifyCode, WORD id) const
	{
		auto it = std::find_if(m_on_control.begin(), m_on_control.end(),
				[&](const OnControlItem& item) { return item.is_match(wNotifyCode, id); });
		return it != m_on_control.end() ? &(*it) : nullptr;
	}
	const OnControlRangeItem* find_control_range_item(WORD wNotifyCode, WORD id) const
	{
		auto it = std::find_if(m_on_control_range.begin(), m_on_control_range.end(),
				[&](const OnControlRangeItem& item) { return item.is_in_range(id); });
		return it != m_on_control_range.end() ? &(*it) : nullptr;
	}

	bool is_id_already_used_ON_COMMAND_(WORD id) const
	{
		return m_on_command.contains(id) || m_on_command_ex.contains(id)
			|| find_command_range(id) != nullptr || find_command_ex_range(id) != nullptr;
	}
	bool is_id_range_already_used_ON_COMMAND_RANGE_(WORD id_first, WORD id_last) const
	{
		bool is_used = false;
		for (const auto& [id, func] : m_on_command) { is_used |= (id >= id_first && id <= id_last); }
		for (const auto& [id, func] : m_on_command_ex) { is_used |= (id >= id_first && id <= id_last); }
		for (const OnCommandRangeItem& item : m_on_command_range) { is_used |= item.is_overlap(id_first, id_last); }
		for (const OnCommandExRangeItem& item : m_on_command_ex_range) { is_used |= item.is_overlap(id_first, id_last); }
		return is_used;
	}

	bool is_id_and_code_already_used_ON_CONTROL_(WORD wNotifyCode, WORD id) const
	{
		return find_control_item(wNotifyCode, id) != nullptr || find_control_range_item(wNotifyCode, id) != nullptr;
	}
	bool is_id_range_and_code_already_used_ON_CONTROL_RANGE_(WORD wNotifyCode, WORD id_first, WORD id_last) const
	{
		bool is_used = false;
		for (const OnControlItem& item : m_on_control) { is_used |= (item.wNotifyCode_ == wNotifyCode && item.is_in_range(id_first, id_last)); }
		for (const OnControlRangeItem& item : m_on_control_range) { is_used |= (item.wNotifyCode_ == wNotifyCode && item.is_overlap(id_first, id_last)); }
		return is_used;
	}
};

