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
export typedef std::function<void(UINT id)> OnCommandRangeCallbackFunc;
export typedef std::function<bool()> OnCommandExCallbackFunc;
export typedef std::function<bool(UINT id)> OnCommandExRangeCallbackFunc;
export typedef std::function<void(NMHDR*, LRESULT*)> OnNotifyCallbackFunc;
export typedef std::function<bool(NMHDR*, LRESULT*)> OnNotifyExCallbackFunc;
export typedef std::function<void(UINT, NMHDR*, LRESULT*)> OnNotifyRangeCallbackFunc;
export typedef std::function<bool(UINT, NMHDR*, LRESULT*)> OnNotifyExRangeCallbackFunc;
export typedef std::function<LRESULT(WPARAM, LPARAM)> OnMessageCallbackFunc;
export typedef std::function<LRESULT(UINT, WPARAM, LPARAM)> OnMessagesCallbackFunc;

struct range_item_base
{
	UINT id_first_, id_last_;
	range_item_base(UINT id, UINT id_last) : id_first_{id}, id_last_{id_last} {}

	bool is_in_range(UINT id) const { return id >= id_first_ && id <= id_last_; }

	bool is_overlap(UINT id_first, UINT id_last) const
	{
		return (id_first >= id_first_ && id_first <= id_last_) || (id_last >= id_first_ && id_last <= id_last_);
	}
};

struct OnCommandRangeItem : public range_item_base
{
	OnCommandRangeCallbackFunc func_;

	OnCommandRangeItem(UINT id, UINT id_last, OnCommandRangeCallbackFunc func)
			: range_item_base(id, id_last), func_{func} {}
};

struct OnCommandExRangeItem : public range_item_base
{
	OnCommandExRangeCallbackFunc func_;

	OnCommandExRangeItem(UINT id, UINT id_last, OnCommandExRangeCallbackFunc func)
			: range_item_base(id, id_last), func_{func} {}
};

struct OnControlItem
{
	UINT wNotifyCode_, id_;
	OnCommandCallbackFunc func_;

	OnControlItem(UINT wNotifyCode, UINT id, OnCommandCallbackFunc func)
			: wNotifyCode_{wNotifyCode}, id_{id}, func_{func} {}

	bool is_match(UINT wNotifyCode, UINT id) const { return wNotifyCode_ == wNotifyCode && id_ == id; }
	bool is_in_range(UINT wNotifyCode, UINT id_first, UINT id_last) const { return id_ >= id_first && id_ <= id_last; }
};

struct OnControlRangeItem : public range_item_base
{
	UINT wNotifyCode_;
	OnCommandRangeCallbackFunc func_;

	OnControlRangeItem(UINT wNotifyCode, UINT id, UINT id_last, OnCommandRangeCallbackFunc func)
			: range_item_base(id, id_last), wNotifyCode_{wNotifyCode}, func_{ func } {}
};

struct OnNotifyItem
{
	UINT wNotifyCode_, id_;
	OnNotifyCallbackFunc func_;

	OnNotifyItem(UINT wNotifyCode, UINT id, OnNotifyCallbackFunc func)
			: wNotifyCode_{ wNotifyCode }, id_{ id }, func_{ func } {}

	bool is_match(UINT wNotifyCode, UINT id) const { return wNotifyCode_ == wNotifyCode && id_ == id; }
	bool is_in_range(UINT wNotifyCode, UINT id_first, UINT id_last) const { return id_ >= id_first && id_ <= id_last; }
};
struct OnNotifyExItem
{
	UINT wNotifyCode_, id_;
	OnNotifyExCallbackFunc func_;

	OnNotifyExItem(UINT wNotifyCode, UINT id, OnNotifyExCallbackFunc func)
			: wNotifyCode_{ wNotifyCode }, id_{ id }, func_{ func } {}

	bool is_match(UINT wNotifyCode, UINT id) const { return wNotifyCode_ == wNotifyCode && id_ == id; }
	bool is_in_range(UINT wNotifyCode, UINT id_first, UINT id_last) const { return id_ >= id_first && id_ <= id_last; }
};
struct OnNotifyRangeItem : public range_item_base
{
	UINT wNotifyCode_;
	OnNotifyRangeCallbackFunc func_;

	OnNotifyRangeItem(UINT wNotifyCode, UINT id, UINT id_last, OnNotifyRangeCallbackFunc func)
			: wNotifyCode_{wNotifyCode}, range_item_base(id, id_last), func_{ func } {}
};
struct OnNotifyExRangeItem : public range_item_base
{
	UINT wNotifyCode_;
	OnNotifyExRangeCallbackFunc func_;

	OnNotifyExRangeItem(UINT wNotifyCode, UINT id, UINT id_last, OnNotifyExRangeCallbackFunc func)
			: wNotifyCode_{wNotifyCode}, range_item_base(id, id_last), func_{ func } {}
};

struct OnMessages
{
	std::vector<UINT> messages_;
	OnMessagesCallbackFunc func_;

	OnMessages(const std::vector<UINT>& messages, OnMessagesCallbackFunc func)
			: messages_{messages}, func_{func} {}

	bool is_any_message_found(const std::vector<UINT>& messages) const
	{
		for (UINT msg : messages)
		{
			if (is_message_found(msg))
			{
				return true;
			}
		}
		return false;
	}
	bool is_message_found(UINT message) const
	{
		return std::find(messages_.begin(), messages_.end(), message) != messages_.end();
	}
};

// Message map - to (partially) replace MFC message map.
// see: C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\atlmfc\include\afxmsg_.h
export class XeMessageMap
{
protected:
	// WM_COMMAND handlers - source = BN_CLICKED (=0).
	std::map<UINT, OnCommandCallbackFunc>		m_on_command;
	std::map<UINT, OnCommandExCallbackFunc>		m_on_command_ex;

	std::vector<OnCommandRangeItem>				m_on_command_range;
	std::vector<OnCommandExRangeItem>			m_on_command_ex_range;

	// WM_COMMAND handlers - source = any code.
	std::vector<OnControlItem>					m_on_control;
	std::vector<OnControlRangeItem>				m_on_control_range;

	// WM_NOTIFY handlers.
	std::vector<OnNotifyItem>					m_on_notify;
	std::vector<OnNotifyExItem>					m_on_notify_ex;
	std::vector<OnNotifyRangeItem>				m_on_notify_range;
	std::vector<OnNotifyExRangeItem>			m_on_notify_ex_range;

	// On message handlers.
	std::map<UINT, OnMessageCallbackFunc>		m_on_message;
	std::vector<OnMessages>						m_on_messages;

#pragma region add_to_map
public:
	// WM_COMMAND + BN_CLICKED
	void ON_COMMAND(UINT id, OnCommandCallbackFunc func)
	{
		XeASSERT(!is_id_already_used_ON_COMMAND_(id));
		m_on_command[id] = func;
	}

	void ON_COMMAND_RANGE(UINT id, UINT idLast, OnCommandRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_COMMAND_RANGE_(id, idLast));
		m_on_command_range.push_back(OnCommandRangeItem(id, idLast, func));
	}

	void ON_COMMAND_EX(UINT id, OnCommandExCallbackFunc func)
	{
		XeASSERT(!is_id_already_used_ON_COMMAND_(id));
		m_on_command_ex[id] = func;
	}

	void ON_COMMAND_EX_RANGE(UINT id, UINT idLast, OnCommandExRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_COMMAND_RANGE_(id, idLast));
		m_on_command_ex_range.push_back(OnCommandExRangeItem(id, idLast, func));
	}

	// for general controls - WM_COMMAND + notify code.
	void ON_CONTROL(UINT wNotifyCode, UINT id, OnCommandCallbackFunc func)
	{
		XeASSERT(!is_id_and_code_already_used_ON_CONTROL_(wNotifyCode, id));
		m_on_control.push_back(OnControlItem(wNotifyCode, id, func));
	}

	void ON_CONTROL_RANGE(UINT wNotifyCode, UINT id, UINT idLast, OnCommandRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_and_code_already_used_ON_CONTROL_RANGE_(wNotifyCode, id, idLast));
		m_on_control_range.push_back(OnControlRangeItem(wNotifyCode, id, idLast, func));
	}

	// WM_NOTIFY + notify code + ctrl id.
	void ON_NOTIFY(UINT wNotifyCode, UINT id, OnNotifyCallbackFunc func)
	{
		XeASSERT(!is_id_and_code_already_used_ON_NOTIFY_(wNotifyCode, id));
		m_on_notify.push_back(OnNotifyItem(wNotifyCode, id, func));
	}
	void ON_NOTIFY_EX(UINT wNotifyCode, UINT id, OnNotifyExCallbackFunc func)
	{
		XeASSERT(!is_id_and_code_already_used_ON_NOTIFY_(wNotifyCode, id));
		m_on_notify_ex.push_back(OnNotifyExItem(wNotifyCode, id, func));
	}
	void ON_NOTIFY_RANGE(UINT wNotifyCode, UINT id, UINT idLast, OnNotifyRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_NOTIFY_RANGE_(wNotifyCode, id, idLast));
		m_on_notify_range.push_back(OnNotifyRangeItem(wNotifyCode, id, idLast, func));
	}
	void ON_NOTIFY_EX_RANGE(UINT wNotifyCode, UINT id, UINT idLast, OnNotifyExRangeCallbackFunc func)
	{
		XeASSERT(!is_id_range_already_used_ON_NOTIFY_RANGE_(wNotifyCode, id, idLast));
		m_on_notify_ex_range.push_back(OnNotifyExRangeItem(wNotifyCode, id, idLast, func));
	}

	void ON_MESSAGE(UINT msg, OnMessageCallbackFunc func)
	{
		XeASSERT(!is_msg_already_used_ON_MESSAGE_(msg));
		m_on_message[msg] = func;
	}
	void ON_MESSAGES(const std::vector<UINT>& messages, OnMessagesCallbackFunc func)
	{
		XeASSERT(!is_messages_already_used_ON_MESSAGES_(messages));
		m_on_messages.push_back(OnMessages(messages, func));
	}

#pragma endregion add_to_map

#pragma region call_map_function
public:
	bool handle_WM_COMMAND(UINT wSource, UINT wID, HWND sender) const
	{
		if (wSource == BN_CLICKED)
		{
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

	bool handle_WM_NOTIFY(WPARAM wParam, LPARAM lParam, LRESULT* result) const
	{
		*result = 0;
		NMHDR* pNMhdr = reinterpret_cast<NMHDR*>(lParam);
		UINT id = (UINT)pNMhdr->idFrom;
		const OnNotifyItem* notify_item = find_notify_item(pNMhdr->code, id);
		if (notify_item)
		{
			notify_item->func_(pNMhdr, result);
			return true;
		}
		const OnNotifyExItem* notify_ex_item = find_notify_ex_item(pNMhdr->code, id);
		if (notify_ex_item)
		{
			if (notify_ex_item->func_(pNMhdr, result))
			{
				return true;
			}
		}
		const OnNotifyRangeItem* notify_range_item = find_notify_range_item(pNMhdr->code, id);
		if (notify_range_item)
		{
			notify_range_item->func_(id, pNMhdr, result);
			return true;
		}
		const OnNotifyExRangeItem* notify_ex_range_item = find_notify_ex_range_item(pNMhdr->code, id);
		if (notify_ex_range_item)
		{
			if (notify_ex_range_item->func_(id, pNMhdr, result))
			{
				return true;
			}
		}
		return false;
	}

	bool handle_ON_MESSAGE(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result)
	{
		auto it = m_on_message.find(msg);
		if (it != m_on_message.end())
		{
			*result = it->second(wParam, lParam);
			return true;
		}
		const OnMessages* msg_handler = find_message_handler(msg);
		if (msg_handler)
		{
			*result = msg_handler->func_(msg, wParam, lParam);
			return true;
		}
		return false;
	}
#pragma endregion call_map_function

protected:
	const OnCommandRangeItem* find_command_range(UINT id) const
	{
		auto it = std::find_if(m_on_command_range.begin(), m_on_command_range.end(),
				[&](const OnCommandRangeItem& item) { return item.is_in_range(id); });
		return it != m_on_command_range.end() ? &(*it) : nullptr;
	}
	const OnCommandExRangeItem* find_command_ex_range(UINT id) const
	{
		auto it = std::find_if(m_on_command_ex_range.begin(), m_on_command_ex_range.end(),
				[&](const OnCommandExRangeItem& item) { return item.is_in_range(id); });
		return it != m_on_command_ex_range.end() ? &(*it) : nullptr;
	}

	const OnControlItem* find_control_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_control.begin(), m_on_control.end(),
				[&](const OnControlItem& item) { return item.is_match(wNotifyCode, id); });
		return it != m_on_control.end() ? &(*it) : nullptr;
	}
	const OnControlRangeItem* find_control_range_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_control_range.begin(), m_on_control_range.end(),
				[&](const OnControlRangeItem& item) { return wNotifyCode == item.wNotifyCode_ && item.is_in_range(id); });
		return it != m_on_control_range.end() ? &(*it) : nullptr;
	}

	const OnNotifyItem* find_notify_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_notify.begin(), m_on_notify.end(),
				[&](const OnNotifyItem& item) { return item.is_match(wNotifyCode, id); });
		return it != m_on_notify.end() ? &(*it) : nullptr;
	}
	const OnNotifyExItem* find_notify_ex_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_notify_ex.begin(), m_on_notify_ex.end(),
				[&](const OnNotifyExItem& item) { return item.is_match(wNotifyCode, id); });
		return it != m_on_notify_ex.end() ? &(*it) : nullptr;
	}
	const OnNotifyRangeItem* find_notify_range_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_notify_range.begin(), m_on_notify_range.end(),
				[&](const OnNotifyRangeItem& item) { return wNotifyCode == item.wNotifyCode_ && item.is_in_range(id); });
		return it != m_on_notify_range.end() ? &(*it) : nullptr;
	}
	const OnNotifyExRangeItem* find_notify_ex_range_item(UINT wNotifyCode, UINT id) const
	{
		auto it = std::find_if(m_on_notify_ex_range.begin(), m_on_notify_ex_range.end(),
				[&](const OnNotifyExRangeItem& item) { return wNotifyCode == item.wNotifyCode_ && item.is_in_range(id); });
		return it != m_on_notify_ex_range.end() ? &(*it) : nullptr;
	}

	const OnMessages* find_message_handler(UINT msg)
	{
		for (const OnMessages& on_messages : m_on_messages)
		{
			if (on_messages.is_message_found(msg))
			{
				return &on_messages;
			}
		}
		return nullptr;
	}

	bool is_id_already_used_ON_COMMAND_(UINT id) const
	{
		return m_on_command.contains(id) || m_on_command_ex.contains(id)
			|| find_command_range(id) != nullptr || find_command_ex_range(id) != nullptr;
	}
	bool is_id_range_already_used_ON_COMMAND_RANGE_(UINT id_first, UINT id_last) const
	{
		bool is_used = false;
		for (const auto& [id, func] : m_on_command) { is_used |= (id >= id_first && id <= id_last); }
		for (const auto& [id, func] : m_on_command_ex) { is_used |= (id >= id_first && id <= id_last); }
		for (const OnCommandRangeItem& item : m_on_command_range) { is_used |= item.is_overlap(id_first, id_last); }
		for (const OnCommandExRangeItem& item : m_on_command_ex_range) { is_used |= item.is_overlap(id_first, id_last); }
		return is_used;
	}

	bool is_id_and_code_already_used_ON_CONTROL_(UINT wNotifyCode, UINT id) const
	{
		return find_control_item(wNotifyCode, id) != nullptr || find_control_range_item(wNotifyCode, id) != nullptr;
	}
	bool is_id_range_and_code_already_used_ON_CONTROL_RANGE_(UINT wNotifyCode, UINT id_first, UINT id_last) const
	{
		bool is_used = false;
		for (const OnControlItem& item : m_on_control) { is_used |= item.is_in_range(wNotifyCode, id_first, id_last); }
		for (const OnControlRangeItem& item : m_on_control_range) { is_used |= (item.wNotifyCode_ == wNotifyCode && item.is_overlap(id_first, id_last)); }
		return is_used;
	}

	bool is_id_and_code_already_used_ON_NOTIFY_(UINT wNotifyCode, UINT id)
	{
		return find_notify_item(wNotifyCode, id) != nullptr || find_notify_ex_item(wNotifyCode, id) != nullptr
				|| find_notify_range_item(wNotifyCode, id) != nullptr || find_notify_ex_range_item(wNotifyCode, id) != nullptr;
	}
	bool is_id_range_already_used_ON_NOTIFY_RANGE_(UINT wNotifyCode, UINT id_first, UINT id_last) const
	{
		bool is_used = false;
		for (const auto& item : m_on_notify)          { is_used |= (item.wNotifyCode_ == wNotifyCode && item.id_ >= id_first && item.id_ <= id_last); }
		for (const auto& item : m_on_notify_ex)       { is_used |= (item.wNotifyCode_ == wNotifyCode && item.id_ >= id_first && item.id_ <= id_last); }
		for (const auto& item : m_on_notify_range)    { is_used |= (item.wNotifyCode_ == wNotifyCode && item.is_overlap(id_first, id_last)); }
		for (const auto& item : m_on_notify_ex_range) { is_used |= (item.wNotifyCode_ == wNotifyCode && item.is_overlap(id_first, id_last)); }
		return is_used;
	}

	bool is_msg_already_used_ON_MESSAGE_(UINT msg)
	{
		return m_on_message.contains(msg) || is_messages_already_used_ON_MESSAGES_({msg});
	}
	bool is_messages_already_used_ON_MESSAGES_(const std::vector<UINT>& messages)
	{
		for (UINT msg : messages)
		{
			if (m_on_message.contains(msg))
			{
				return true;
			}
		}
		for (const OnMessages& on_messages : m_on_messages)
		{
			if (on_messages.is_any_message_found(messages))
			{
				return true;
			}
		}
		return false;
	}
};

